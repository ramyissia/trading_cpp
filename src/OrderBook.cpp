#include "OrderBook.h"
#include "Exceptions.h"
#include <algorithm>
#include <ctime>
#include <iomanip>

// Build a "YYYY-MM-DD HH:MM:SS" timestamp for a trade.
static std::string nowTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}

OrderBook::OrderBook(Instrument* instrument) : instrument(instrument) {}

OrderBook::~OrderBook() {
    for (Order* o : buyOrders)  delete o;
    for (Order* o : sellOrders) delete o;
}

OrderBook::OrderBook(OrderBook&& other) noexcept
    : instrument(other.instrument),
      buyOrders(std::move(other.buyOrders)),
      sellOrders(std::move(other.sellOrders)) {
    other.instrument = nullptr;
}

OrderBook& OrderBook::operator=(OrderBook&& other) noexcept {
    if (this != &other) {
        for (Order* o : buyOrders)  delete o;
        for (Order* o : sellOrders) delete o;
        instrument = other.instrument;
        buyOrders  = std::move(other.buyOrders);
        sellOrders = std::move(other.sellOrders);
        other.instrument = nullptr;
    }
    return *this;
}

Instrument* OrderBook::getInstrument() const { return instrument; }

void OrderBook::sortBook() {
    // Highest bid first; equal prices keep insertion order (FIFO).
    std::stable_sort(buyOrders.begin(), buyOrders.end(),
        [](const Order* a, const Order* b) {
            return a->matchPrice() > b->matchPrice();
        });
    // Lowest ask first; equal prices keep insertion order (FIFO).
    std::stable_sort(sellOrders.begin(), sellOrders.end(),
        [](const Order* a, const Order* b) {
            return a->matchPrice() < b->matchPrice();
        });
}

void OrderBook::addOrder(Order* order) {
    if (!order)
        throw InvalidOrderException("null order");
    if (!(*order->getInstrument() == *instrument))
        throw InvalidOrderException("order does not belong to this book");

    if (order->isBuy())
        buyOrders.push_back(order);
    else
        sellOrders.push_back(order);
    sortBook();
}

// Decide the execution price. The passive (resting) limit price is used so
// the aggressor receives price improvement; if both are market orders the
// instrument's current market price is used.
static double executionPrice(const Order* buy, const Order* sell,
                             const Instrument* instrument) {
    if (!sell->isMarket()) return sell->matchPrice();
    if (!buy->isMarket())  return buy->matchPrice();
    return instrument->getMarketPrice();
}

int OrderBook::match(std::vector<Trade*>& allTrades, int& nextTradeId) {
    int generated = 0;
    sortBook();

    while (!buyOrders.empty() && !sellOrders.empty()) {
        Order* buy  = buyOrders.front();
        Order* sell = sellOrders.front();

        // No crossing: best bid is below best ask -> stop.
        if (buy->matchPrice() < sell->matchPrice())
            break;

        // Avoid a client trading against himself (would be a wash trade).
        if (*buy->getClient() == *sell->getClient()) {
            // Drop whichever side is smaller to make progress, here the sell.
            sellOrders.erase(sellOrders.begin());
            delete sell;
            continue;
        }

        int    qty   = std::min(buy->getQuantity(), sell->getQuantity());
        double price = executionPrice(buy, sell, instrument);
        double cost  = qty * price;

        Client* buyer  = buy->getClient();
        Client* seller = sell->getClient();

        // Safety re-validation at execution time. If something is wrong we
        // discard the offending order rather than corrupting balances.
        if (buyer->getCash() < cost) {
            buyOrders.erase(buyOrders.begin());
            delete buy;
            continue;
        }
        if (seller->getPortfolio().sharesOf(instrument) < qty) {
            sellOrders.erase(sellOrders.begin());
            delete sell;
            continue;
        }

        // --- settle the trade ---------------------------------------------
        buyer->debit(cost);
        seller->credit(cost);
        buyer->getPortfolio().buy(instrument, qty, price);
        seller->getPortfolio().sell(instrument, qty, price);
        instrument->setMarketPrice(price);   // last traded price

        Trade* trade = new Trade(nextTradeId++, buyer, seller, instrument,
                                 qty, price, nowTimestamp());
        allTrades.push_back(trade);
        ++generated;

        // --- update / remove the orders -----------------------------------
        buy->reduce(qty);
        sell->reduce(qty);
        if (buy->isFilled())  { buyOrders.erase(buyOrders.begin());  delete buy; }
        if (sell->isFilled()) { sellOrders.erase(sellOrders.begin()); delete sell; }
    }
    return generated;
}

bool OrderBook::empty() const {
    return buyOrders.empty() && sellOrders.empty();
}

const std::vector<Order*>& OrderBook::getBuyOrders() const { return buyOrders; }
const std::vector<Order*>& OrderBook::getSellOrders() const { return sellOrders; }

std::ostream& operator<<(std::ostream& os, const OrderBook& book) {
    os << "===== Order book: " << book.instrument->getSymbol()
       << " (" << book.instrument->getCompanyName() << ") =====\n";
    os << "  -- BUY side (highest first) --\n";
    if (book.buyOrders.empty())
        os << "    (no buy orders)\n";
    for (const Order* o : book.buyOrders)
        os << "    " << *o << "\n";
    os << "  -- SELL side (lowest first) --\n";
    if (book.sellOrders.empty())
        os << "    (no sell orders)\n";
    for (const Order* o : book.sellOrders)
        os << "    " << *o << "\n";
    return os;
}
