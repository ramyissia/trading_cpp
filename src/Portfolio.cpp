#include "Portfolio.h"
#include "Exceptions.h"

Position* Portfolio::findPosition(const Instrument* instrument) {
    for (Position& p : positions)
        if (*p.getInstrument() == *instrument)
            return &p;
    return nullptr;
}

const Position* Portfolio::findPosition(const Instrument* instrument) const {
    for (const Position& p : positions)
        if (*p.getInstrument() == *instrument)
            return &p;
    return nullptr;
}

int Portfolio::sharesOf(const Instrument* instrument) const {
    const Position* p = findPosition(instrument);
    return p ? p->getQuantity() : 0;
}

void Portfolio::buy(Instrument* instrument, int quantity, double price) {
    Position* p = findPosition(instrument);
    if (!p) {
        positions.emplace_back(instrument);   // create a new position
        p = &positions.back();
    }
    *p += Lot{quantity, price};                // operator+=
}

void Portfolio::sell(Instrument* instrument, int quantity, double price) {
    Position* p = findPosition(instrument);
    if (!p)
        throw InsufficientSharesException(
            "no position on " + instrument->getSymbol());
    *p -= Lot{quantity, price};                // operator-= (may throw)
}

double Portfolio::totalMarketValue() const {
    double total = 0.0;
    for (const Position& p : positions)
        total += p.marketValue();
    return total;
}

double Portfolio::totalRealizedPL() const {
    double total = 0.0;
    for (const Position& p : positions)
        total += p.getRealizedPL();
    return total;
}

double Portfolio::totalUnrealizedPL() const {
    double total = 0.0;
    for (const Position& p : positions)
        total += p.unrealizedPL();
    return total;
}

const std::vector<Position>& Portfolio::getPositions() const { return positions; }

bool Portfolio::empty() const {
    for (const Position& p : positions)
        if (p.getQuantity() > 0)
            return false;
    return true;
}

std::ostream& operator<<(std::ostream& os, const Portfolio& pf) {
    if (pf.empty()) {
        os << "    (empty portfolio)\n";
        return os;
    }
    for (const Position& p : pf.positions) {
        if (p.getQuantity() > 0)
            os << "    " << p << "\n";
    }
    return os;
}
