#ifndef CLIENT_H
#define CLIENT_H

#include "Portfolio.h"
#include <string>
#include <iostream>

// ---------------------------------------------------------------------------
//  Client: a trader with a unique id, a cash balance and a portfolio.
//  Negative balances are forbidden (enforced by debit()).
//  Demonstrates operator overloading (==, <<) and references.
// ---------------------------------------------------------------------------
class Client {
private:
    int         id;        // unique identifier
    std::string name;      // full name
    double      cash;      // cash balance (never negative)
    Portfolio   portfolio; // owned positions

public:
    Client(int id, const std::string& name, double cash = 0.0);

    // --- accessors ---------------------------------------------------------
    int                getId() const;
    const std::string& getName() const;
    double             getCash() const;

    // Portfolio access by reference (no copy).
    Portfolio&         getPortfolio();
    const Portfolio&   getPortfolio() const;

    // --- cash operations ---------------------------------------------------
    void deposit(double amount);              // add cash
    void debit(double amount);                // remove cash, throws if < 0
    void credit(double amount);               // add cash (after a sale)

    // --- reporting ---------------------------------------------------------
    double portfolioValue() const;            // market value of holdings
    double totalAccountValue() const;         // cash + portfolio value

    // --- operator overloading ---------------------------------------------
    // Two clients are equal when they share the same id.
    bool operator==(const Client& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Client& c);
};

#endif // CLIENT_H
