#include "TradingPlatform.h"
#include "Exceptions.h"
#include <algorithm>

TradingPlatform::~TradingPlatform() {
    for (Trade* t : trades)        delete t;
    for (Client* c : clients)      delete c;
    for (Instrument* i : instruments) delete i;
    // orderBooks free their own resting orders in their destructor.
}

Client* TradingPlatform::createClient(const std::string& name, double initialCash) {
    Client* c = new Client(nextClientId++, name, initialCash);
    clients.push_back(c);
    return c;
}

Instrument* TradingPlatform::createInstrument(const std::string& symbol,
                                              const std::string& companyName,
                                              double marketPrice) {
    // Reject duplicate symbols.
    for (Instrument* i : instruments)
        if (i->getSymbol() == symbol)
            throw InvalidOrderException("instrument " + symbol + " already exists");
    if (marketPrice < 0.0)
        throw InvalidOrderException("market price cannot be negative");

    Instrument* inst = new Instrument(symbol, companyName, marketPrice);
    instruments.push_back(inst);
    // Create the matching order book for this instrument.
    orderBooks.emplace(symbol, OrderBook(inst));
    return inst;
}

Client& TradingPlatform::findClient(int id) {
    for (Client* c : clients)
        if (c->getId() == id)
            return *c;
    throw ClientNotFoundException("id " + std::to_string(id));
}

Instrument& TradingPlatform::findInstrument(const std::string& symbol) {
    for (Instrument* i : instruments)
        if (i->getSymbol() == symbol)
            return *i;
    throw InstrumentNotFoundException(symbol);
}

void TradingPlatform::deposit(int clientId, double amount) {
    findClient(clientId).deposit(amount);   // may throw InvalidOrderException
}

Order* TradingPlatform::placeOrder(int clientId, const std::string& symbol,
                                   OrderType type, int quantity, double price) {
    if (quantity <= 0)
        throw InvalidOrderException("quantity must be strictly positive");

    Client&     client     = findClient(clientId);
    Instrument& instrument = findInstrument(symbol);

    const bool isBuy = (type == OrderType::MarketBuy || type == OrderType::LimitBuy);
    const bool isMkt = (type == OrderType::MarketBuy || type == OrderType::MarketSell);

    if (!isMkt && price <= 0.0)
        throw InvalidOrderException("limit price must be strictly positive");

    // --- pre-trade validation ---------------------------------------------
    if (isBuy) {
        // Estimate the cash needed: limit price for limit orders, current
        // market price for market orders.
        double refPrice = isMkt ? instrument.getMarketPrice() : price;
        double needed   = refPrice * quantity;
        if (needed > client.getCash())
            throw InsufficientFundsException(
                client.getName() + " needs " + std::to_string(needed) +
                " but only has " + std::to_string(client.getCash()));
    } else {
        int owned = client.getPortfolio().sharesOf(&instrument);
        if (owned < quantity)
            throw InsufficientSharesException(
                client.getName() + " owns " + std::to_string(owned) +
                " " + symbol + " but tries to sell " + std::to_string(quantity));
    }

    // --- build the polymorphic order --------------------------------------
    Order* order = nullptr;
    switch (type) {
        case OrderType::MarketBuy:
            order = new MarketBuyOrder(nextOrderId++, &client, &instrument, quantity);
            break;
        case OrderType::MarketSell:
            order = new MarketSellOrder(nextOrderId++, &client, &instrument, quantity);
            break;
        case OrderType::LimitBuy:
            order = new LimitBuyOrder(nextOrderId++, &client, &instrument, quantity, price);
            break;
        case OrderType::LimitSell:
            order = new LimitSellOrder(nextOrderId++, &client, &instrument, quantity, price);
            break;
    }

    orderBooks.at(symbol).addOrder(order);   // book takes ownership
    return order;
}

int TradingPlatform::matchInstrument(const std::string& symbol) {
    auto it = orderBooks.find(symbol);
    if (it == orderBooks.end())
        throw InstrumentNotFoundException(symbol);
    return it->second.match(trades, nextTradeId);
}

int TradingPlatform::matchAll() {
    int total = 0;
    for (auto& kv : orderBooks)
        total += kv.second.match(trades, nextTradeId);
    return total;
}

const std::vector<Client*>&     TradingPlatform::getClients() const { return clients; }
const std::vector<Instrument*>& TradingPlatform::getInstruments() const { return instruments; }
const std::vector<Trade*>&      TradingPlatform::getTrades() const { return trades; }

const OrderBook& TradingPlatform::getOrderBook(const std::string& symbol) {
    auto it = orderBooks.find(symbol);
    if (it == orderBooks.end())
        throw InstrumentNotFoundException(symbol);
    return it->second;
}

double TradingPlatform::tradingVolume() const {
    double vol = 0.0;
    for (const Trade* t : trades)
        vol += t->notional();
    return vol;
}

std::string TradingPlatform::mostTradedInstrument() const {
    std::map<std::string, long long> volumeBySymbol;   // shares traded
    for (const Trade* t : trades)
        volumeBySymbol[t->getInstrument()->getSymbol()] += t->getQuantity();

    std::string best;
    long long   bestQty = -1;
    for (const auto& kv : volumeBySymbol)
        if (kv.second > bestQty) { bestQty = kv.second; best = kv.first; }
    return best.empty() ? "(none)" : best;
}
