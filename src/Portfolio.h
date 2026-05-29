#ifndef PORTFOLIO_H
#define PORTFOLIO_H

#include "Position.h"
#include "Instrument.h"
#include <vector>
#include <iostream>

// ---------------------------------------------------------------------------
//  Portfolio: the set of positions owned by a client.
//  Demonstrates STL container usage (std::vector<Position>).
//  Updated automatically after every trade through buy()/sell().
// ---------------------------------------------------------------------------
class Portfolio {
private:
    std::vector<Position> positions;   // STL container

public:
    Portfolio() = default;

    // Returns the position for the given instrument, or nullptr if none.
    Position* findPosition(const Instrument* instrument);
    const Position* findPosition(const Instrument* instrument) const;

    // Number of shares currently held for an instrument (0 if none).
    int sharesOf(const Instrument* instrument) const;

    // Apply a buy / sell to the portfolio (creates the position if needed).
    void buy(Instrument* instrument, int quantity, double price);
    void sell(Instrument* instrument, int quantity, double price);

    // --- reporting ---------------------------------------------------------
    double totalMarketValue() const;   // sum of all positions market value
    double totalRealizedPL() const;
    double totalUnrealizedPL() const;

    const std::vector<Position>& getPositions() const;
    bool empty() const;

    friend std::ostream& operator<<(std::ostream& os, const Portfolio& pf);
};

#endif // PORTFOLIO_H
