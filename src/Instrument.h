#ifndef INSTRUMENT_H
#define INSTRUMENT_H

#include <string>
#include <iostream>

// ---------------------------------------------------------------------------
//  Instrument: a tradable financial asset (e.g. AAPL, MSFT, TSLA, AIR).
//  Demonstrates operator overloading: <<, == and <.
// ---------------------------------------------------------------------------

class Instrument {
private:
    std::string symbol;       // e.g. "AAPL"
    std::string companyName;  // e.g. "Apple Inc."
    double      marketPrice;  // current market price

public:
    Instrument(const std::string& symbol,
               const std::string& companyName,
               double marketPrice);

    // --- accessors ---------------------------------------------------------
    const std::string& getSymbol() const;
    const std::string& getCompanyName() const;
    double             getMarketPrice() const;
    void               setMarketPrice(double price);

    // --- operator overloading ---------------------------------------------
    // Two instruments are equal when they share the same symbol.
    bool operator==(const Instrument& other) const;
    // Ordering is alphabetical on the symbol (used for sorted containers).
    bool operator<(const Instrument& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Instrument& inst);
};

#endif // INSTRUMENT_H
