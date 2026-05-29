#ifndef TRADINGPLATFORM_H
#define TRADINGPLATFORM_H

#include "Client.h"
#include "Instrument.h"
#include "Order.h"
#include "Trade.h"
#include "OrderBook.h"
#include <vector>
#include <map>
#include <string>

// The four order types the platform supports.
enum class OrderType {
    MarketBuy,
    MarketSell,
    LimitBuy,
    LimitSell
};

// ---------------------------------------------------------------------------
//  TradingPlatform: the central facade owning clients, instruments, the order
//  books (one per instrument) and the trade history. It performs order
//  validation before accepting an order and exposes the matching engine.
//  It owns all heap objects and frees them in its destructor.
// ---------------------------------------------------------------------------
class TradingPlatform {
private:
    std::vector<Client*>            clients;
    std::vector<Instrument*>        instruments;
    std::map<std::string, OrderBook> orderBooks;   // keyed by symbol
    std::vector<Trade*>             trades;

    int nextClientId = 1;
    int nextOrderId  = 1;
    int nextTradeId  = 1;

public:
    TradingPlatform() = default;
    ~TradingPlatform();

    TradingPlatform(const TradingPlatform&) = delete;
    TradingPlatform& operator=(const TradingPlatform&) = delete;

    // --- creation ----------------------------------------------------------
    Client*     createClient(const std::string& name, double initialCash = 0.0);
    Instrument* createInstrument(const std::string& symbol,
                                 const std::string& companyName,
                                 double marketPrice);

    // --- lookups (throw if not found) -------------------------------------
    Client&     findClient(int id);
    Instrument& findInstrument(const std::string& symbol);

    // --- operations --------------------------------------------------------
    void deposit(int clientId, double amount);

    // Validate and place an order. 'price' is ignored for market orders.
    // Returns the created order (owned by the order book).
    Order* placeOrder(int clientId, const std::string& symbol,
                      OrderType type, int quantity, double price = 0.0);

    // Run the matching engine for one instrument / for all instruments.
    int matchInstrument(const std::string& symbol);
    int matchAll();

    // --- accessors for reporting ------------------------------------------
    const std::vector<Client*>&     getClients() const;
    const std::vector<Instrument*>& getInstruments() const;
    const std::vector<Trade*>&      getTrades() const;
    const OrderBook&                getOrderBook(const std::string& symbol);

    // --- aggregate reports -------------------------------------------------
    double      tradingVolume() const;          // total traded notional
    std::string mostTradedInstrument() const;   // by traded quantity
};

#endif // TRADINGPLATFORM_H
