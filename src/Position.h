#ifndef POSITION_H
#define POSITION_H

#include "Instrument.h"
#include <iostream>

// ---------------------------------------------------------------------------
//  A "Lot" is a (quantity, price) pair that is bought or sold in one trade.
//  It is used by Position::operator+= (buy) and operator-= (sell).
// ---------------------------------------------------------------------------
struct Lot {
    int    quantity;
    double price;
};

// ---------------------------------------------------------------------------
//  Position: a holding of a given instrument inside a portfolio.
//  Keeps the average acquisition price and the realized P/L.
//  Demonstrates: pointer relationship (Position -> Instrument),
//  operator overloading (+=, -=, <<).
// ---------------------------------------------------------------------------
class Position {
private:
    Instrument* instrument;   // pointer relationship (not owned)
    int         quantity;     // number of shares currently held
    double      avgPrice;     // average acquisition price
    double      realizedPL;   // realized profit / loss on closed shares

public:
    explicit Position(Instrument* instrument);

    // --- accessors ---------------------------------------------------------
    Instrument* getInstrument() const;
    int         getQuantity() const;
    double      getAvgPrice() const;
    double      getRealizedPL() const;

    // Current market value of the holding.
    double marketValue() const;
    // Unrealized P/L = (current price - avg price) * quantity.
    double unrealizedPL() const;

    // --- operator overloading ---------------------------------------------
    // Buy a lot: increase the quantity and recompute the average price.
    Position& operator+=(const Lot& lot);
    // Sell a lot: decrease the quantity and accumulate realized P/L.
    // Throws InsufficientSharesException if the lot exceeds the holding.
    Position& operator-=(const Lot& lot);

    friend std::ostream& operator<<(std::ostream& os, const Position& pos);
};

#endif // POSITION_H
