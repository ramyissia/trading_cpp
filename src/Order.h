#ifndef ORDER_H
#define ORDER_H

#include "Client.h"
#include "Instrument.h"
#include <string>
#include <iostream>

// ---------------------------------------------------------------------------
//  Order hierarchy (abstract base + polymorphic derived classes):
//
//      Order (abstract)
//      |-- MarketOrder
//      |     |-- MarketBuyOrder
//      |     `-- MarketSellOrder
//      `-- LimitOrder
//            |-- LimitBuyOrder
//            `-- LimitSellOrder
//
//  Orders are always manipulated through Order* pointers, which is where the
//  polymorphism is demonstrated (isBuy / isMarket / matchPrice / typeName /
//  print are virtual). Pointers also model the relationships
//  Order -> Client and Order -> Instrument.
// ---------------------------------------------------------------------------

// Effective price used by a market buy order so it always crosses the book.
constexpr double MARKET_BUY_PRICE  = 1e12;
// Effective price used by a market sell order so it always crosses the book.
constexpr double MARKET_SELL_PRICE = 0.0;

class Order {
protected:
    int         id;            // unique order id
    Client*     client;        // who placed the order (pointer relationship)
    Instrument* instrument;    // what is being traded (pointer relationship)
    int         quantity;      // remaining quantity (decreases on partial fill)
    int         originalQty;   // quantity at submission time

public:
    Order(int id, Client* client, Instrument* instrument, int quantity);
    virtual ~Order() = default;          // virtual destructor: polymorphic base

    // --- pure virtual behaviour (the heart of the polymorphism) -----------
    virtual bool        isBuy() const = 0;        // buy or sell side
    virtual bool        isMarket() const = 0;     // market or limit
    virtual double      matchPrice() const = 0;   // price used for matching
    virtual std::string typeName() const = 0;     // human readable label

    // --- accessors ---------------------------------------------------------
    int         getId() const;
    Client*     getClient() const;
    Instrument* getInstrument() const;
    int         getQuantity() const;
    int         getOriginalQty() const;

    // Reduce the remaining quantity after a (partial) fill.
    void reduce(int filled);
    bool isFilled() const;

    // --- operator overloading ---------------------------------------------
    // Equality on order id.
    bool operator==(const Order& other) const;
    // Ordering by effective matching price (used by sorting helpers).
    bool operator<(const Order& other) const;

    // Polymorphic printing through a virtual helper.
    virtual void print(std::ostream& os) const;
    friend std::ostream& operator<<(std::ostream& os, const Order& o);
};

// --- Intermediate abstract levels -----------------------------------------
class MarketOrder : public Order {
public:
    MarketOrder(int id, Client* client, Instrument* instrument, int quantity);
    bool isMarket() const override;      // always true
};

class LimitOrder : public Order {
protected:
    double limitPrice;                   // the limit price of the order
public:
    LimitOrder(int id, Client* client, Instrument* instrument,
               int quantity, double limitPrice);
    bool   isMarket() const override;    // always false
    double getLimitPrice() const;
};

// --- Concrete leaf classes -------------------------------------------------
class MarketBuyOrder : public MarketOrder {
public:
    MarketBuyOrder(int id, Client* client, Instrument* instrument, int quantity);
    bool        isBuy() const override;       // true
    double      matchPrice() const override;  // MARKET_BUY_PRICE
    std::string typeName() const override;
};

class MarketSellOrder : public MarketOrder {
public:
    MarketSellOrder(int id, Client* client, Instrument* instrument, int quantity);
    bool        isBuy() const override;       // false
    double      matchPrice() const override;  // MARKET_SELL_PRICE
    std::string typeName() const override;
};

class LimitBuyOrder : public LimitOrder {
public:
    LimitBuyOrder(int id, Client* client, Instrument* instrument,
                  int quantity, double limitPrice);
    bool        isBuy() const override;       // true
    double      matchPrice() const override;  // limitPrice
    std::string typeName() const override;
};

class LimitSellOrder : public LimitOrder {
public:
    LimitSellOrder(int id, Client* client, Instrument* instrument,
                   int quantity, double limitPrice);
    bool        isBuy() const override;       // false
    double      matchPrice() const override;  // limitPrice
    std::string typeName() const override;
};

#endif // ORDER_H
