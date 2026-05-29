#include "Trade.h"
#include <iomanip>

Trade::Trade(int id, Client* buyer, Client* seller, Instrument* instrument,
             int quantity, double price, const std::string& timestamp)
    : id(id), buyer(buyer), seller(seller), instrument(instrument),
      quantity(quantity), price(price), timestamp(timestamp) {}

int         Trade::getId() const { return id; }
Client*     Trade::getBuyer() const { return buyer; }
Client*     Trade::getSeller() const { return seller; }
Instrument* Trade::getInstrument() const { return instrument; }
int         Trade::getQuantity() const { return quantity; }
double      Trade::getPrice() const { return price; }
double      Trade::notional() const { return quantity * price; }
const std::string& Trade::getTimestamp() const { return timestamp; }

std::ostream& operator<<(std::ostream& os, const Trade& t) {
    os << "Trade #" << std::setw(3) << t.id
       << " | " << t.timestamp
       << " | " << std::left << std::setw(6) << t.instrument->getSymbol() << std::right
       << " | qty " << std::setw(5) << t.quantity
       << " @ " << std::fixed << std::setprecision(2) << std::setw(9) << t.price
       << " | buyer: " << std::setw(14) << t.buyer->getName()
       << " | seller: " << std::setw(14) << t.seller->getName();
    return os;
}
