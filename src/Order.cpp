#include "Order.h"
#include "Exceptions.h"
#include <iomanip>

// --- Order (abstract base) -------------------------------------------------
Order::Order(int id, Client* client, Instrument* instrument, int quantity)
    : id(id), client(client), instrument(instrument),
      quantity(quantity), originalQty(quantity) {
    if (!client || !instrument)
        throw InvalidOrderException("order needs a client and an instrument");
    if (quantity <= 0)
        throw InvalidOrderException("order quantity must be strictly positive");
}

int         Order::getId() const { return id; }
Client*     Order::getClient() const { return client; }
Instrument* Order::getInstrument() const { return instrument; }
int         Order::getQuantity() const { return quantity; }
int         Order::getOriginalQty() const { return originalQty; }

void Order::reduce(int filled) {
    if (filled < 0 || filled > quantity)
        throw InvalidOrderException("invalid fill quantity");
    quantity -= filled;
}

bool Order::isFilled() const { return quantity == 0; }

bool Order::operator==(const Order& other) const {
    return id == other.id;
}

bool Order::operator<(const Order& other) const {
    return matchPrice() < other.matchPrice();
}

void Order::print(std::ostream& os) const {
    os << "Order #" << std::setw(3) << id
       << " | " << std::left << std::setw(11) << typeName() << std::right
       << " | " << std::setw(14) << client->getName()
       << " | " << std::setw(4) << quantity << "/" << originalQty
       << " " << instrument->getSymbol();
    if (!isMarket())
        os << " @ " << std::fixed << std::setprecision(2) << matchPrice();
    else
        os << " @ MKT";
}

std::ostream& operator<<(std::ostream& os, const Order& o) {
    o.print(os);   // dynamic dispatch
    return os;
}

// --- MarketOrder -----------------------------------------------------------
MarketOrder::MarketOrder(int id, Client* client, Instrument* instrument, int quantity)
    : Order(id, client, instrument, quantity) {}
bool MarketOrder::isMarket() const { return true; }

// --- LimitOrder ------------------------------------------------------------
LimitOrder::LimitOrder(int id, Client* client, Instrument* instrument,
                       int quantity, double limitPrice)
    : Order(id, client, instrument, quantity), limitPrice(limitPrice) {
    if (limitPrice <= 0.0)
        throw InvalidOrderException("limit price must be strictly positive");
}
bool   LimitOrder::isMarket() const { return false; }
double LimitOrder::getLimitPrice() const { return limitPrice; }

// --- MarketBuyOrder --------------------------------------------------------
MarketBuyOrder::MarketBuyOrder(int id, Client* client, Instrument* instrument, int quantity)
    : MarketOrder(id, client, instrument, quantity) {}
bool        MarketBuyOrder::isBuy() const { return true; }
double      MarketBuyOrder::matchPrice() const { return MARKET_BUY_PRICE; }
std::string MarketBuyOrder::typeName() const { return "MARKET BUY"; }

// --- MarketSellOrder -------------------------------------------------------
MarketSellOrder::MarketSellOrder(int id, Client* client, Instrument* instrument, int quantity)
    : MarketOrder(id, client, instrument, quantity) {}
bool        MarketSellOrder::isBuy() const { return false; }
double      MarketSellOrder::matchPrice() const { return MARKET_SELL_PRICE; }
std::string MarketSellOrder::typeName() const { return "MARKET SELL"; }

// --- LimitBuyOrder ---------------------------------------------------------
LimitBuyOrder::LimitBuyOrder(int id, Client* client, Instrument* instrument,
                             int quantity, double limitPrice)
    : LimitOrder(id, client, instrument, quantity, limitPrice) {}
bool        LimitBuyOrder::isBuy() const { return true; }
double      LimitBuyOrder::matchPrice() const { return limitPrice; }
std::string LimitBuyOrder::typeName() const { return "LIMIT BUY"; }

// --- LimitSellOrder --------------------------------------------------------
LimitSellOrder::LimitSellOrder(int id, Client* client, Instrument* instrument,
                               int quantity, double limitPrice)
    : LimitOrder(id, client, instrument, quantity, limitPrice) {}
bool        LimitSellOrder::isBuy() const { return false; }
double      LimitSellOrder::matchPrice() const { return limitPrice; }
std::string LimitSellOrder::typeName() const { return "LIMIT SELL"; }
