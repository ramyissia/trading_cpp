#ifndef TRADE_H
#define TRADE_H

#include "Client.h"
#include "Instrument.h"
#include <string>
#include <iostream>

// ---------------------------------------------------------------------------
//  Trade: an immutable record created every time two orders are matched.
//  Holds pointer relationships to the buyer, the seller and the instrument.
// ---------------------------------------------------------------------------
class Trade {
private:
    int         id;          // unique trade id
    Client*     buyer;       // pointer relationship
    Client*     seller;      // pointer relationship
    Instrument* instrument;  // pointer relationship
    int         quantity;    // traded quantity
    double      price;       // execution price
    std::string timestamp;   // human readable timestamp

public:
    Trade(int id, Client* buyer, Client* seller, Instrument* instrument,
          int quantity, double price, const std::string& timestamp);

    int         getId() const;
    Client*     getBuyer() const;
    Client*     getSeller() const;
    Instrument* getInstrument() const;
    int         getQuantity() const;
    double      getPrice() const;
    double      notional() const;   // quantity * price
    const std::string& getTimestamp() const;

    friend std::ostream& operator<<(std::ostream& os, const Trade& t);
};

#endif // TRADE_H
