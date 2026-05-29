#include "Position.h"
#include "Exceptions.h"
#include <iomanip>

Position::Position(Instrument* instrument)
    : instrument(instrument), quantity(0), avgPrice(0.0), realizedPL(0.0) {}

Instrument* Position::getInstrument() const { return instrument; }
int    Position::getQuantity() const { return quantity; }
double Position::getAvgPrice() const { return avgPrice; }
double Position::getRealizedPL() const { return realizedPL; }

double Position::marketValue() const {
    return quantity * instrument->getMarketPrice();
}

double Position::unrealizedPL() const {
    return (instrument->getMarketPrice() - avgPrice) * quantity;
}

Position& Position::operator+=(const Lot& lot) {
    if (lot.quantity <= 0)
        return *this;
    // Weighted average of the existing holding and the newly bought lot.
    double totalCost = avgPrice * quantity + lot.price * lot.quantity;
    quantity += lot.quantity;
    avgPrice  = totalCost / quantity;
    return *this;
}

Position& Position::operator-=(const Lot& lot) {
    if (lot.quantity <= 0)
        return *this;
    if (lot.quantity > quantity)
        throw InsufficientSharesException(
            "trying to sell " + std::to_string(lot.quantity) +
            " " + instrument->getSymbol() + " but only " +
            std::to_string(quantity) + " owned");
    // Realized P/L is locked in at the difference vs the average price.
    realizedPL += (lot.price - avgPrice) * lot.quantity;
    quantity   -= lot.quantity;
    if (quantity == 0)
        avgPrice = 0.0;
    return *this;
}

std::ostream& operator<<(std::ostream& os, const Position& pos) {
    os << std::left << std::setw(6) << pos.instrument->getSymbol()
       << " | qty " << std::right << std::setw(6) << pos.quantity
       << " | avg " << std::fixed << std::setprecision(2)
       << std::setw(9) << pos.avgPrice
       << " | mkt val " << std::setw(11) << pos.marketValue()
       << " | unreal P/L " << std::setw(10) << pos.unrealizedPL()
       << " | real P/L " << std::setw(10) << pos.realizedPL;
    return os;
}
