# UML Class Diagram — Mini Trading Platform

The diagram below is written in **Mermaid** (renders on GitHub, VS Code with the
Mermaid extension, or https://mermaid.live to export PNG/SVG for the report).

## Order hierarchy (inheritance + polymorphism)

```mermaid
classDiagram
    class Order {
        <<abstract>>
        #int id
        #Client* client
        #Instrument* instrument
        #int quantity
        #int originalQty
        +isBuy() bool*
        +isMarket() bool*
        +matchPrice() double*
        +typeName() string*
        +reduce(int)
        +print(ostream&)
        +operator==(Order&) bool
        +operator<(Order&) bool
    }
    class MarketOrder {
        +isMarket() bool
    }
    class LimitOrder {
        #double limitPrice
        +isMarket() bool
        +getLimitPrice() double
    }
    class MarketBuyOrder
    class MarketSellOrder
    class LimitBuyOrder
    class LimitSellOrder

    Order <|-- MarketOrder
    Order <|-- LimitOrder
    MarketOrder <|-- MarketBuyOrder
    MarketOrder <|-- MarketSellOrder
    LimitOrder <|-- LimitBuyOrder
    LimitOrder <|-- LimitSellOrder
```

## Domain model and relationships

```mermaid
classDiagram
    class TradingPlatform {
        -vector~Client*~ clients
        -vector~Instrument*~ instruments
        -map~string,OrderBook~ orderBooks
        -vector~Trade*~ trades
        +createClient(name, cash) Client*
        +createInstrument(sym, name, price) Instrument*
        +deposit(id, amount)
        +placeOrder(id, sym, type, qty, price) Order*
        +matchInstrument(sym) int
        +matchAll() int
        +tradingVolume() double
        +mostTradedInstrument() string
    }
    class OrderBook {
        -Instrument* instrument
        -vector~Order*~ buyOrders
        -vector~Order*~ sellOrders
        +addOrder(Order*)
        +match(trades, nextId) int
    }
    class Client {
        -int id
        -string name
        -double cash
        -Portfolio portfolio
        +deposit(amount)
        +debit(amount)
        +credit(amount)
        +operator==(Client&) bool
    }
    class Portfolio {
        -vector~Position~ positions
        +buy(inst, qty, price)
        +sell(inst, qty, price)
        +totalMarketValue() double
        +totalRealizedPL() double
        +totalUnrealizedPL() double
    }
    class Position {
        -Instrument* instrument
        -int quantity
        -double avgPrice
        -double realizedPL
        +operator+=(Lot&) Position&
        +operator-=(Lot&) Position&
        +unrealizedPL() double
    }
    class Instrument {
        -string symbol
        -string companyName
        -double marketPrice
        +operator==(Instrument&) bool
        +operator<(Instrument&) bool
    }
    class Trade {
        -int id
        -Client* buyer
        -Client* seller
        -Instrument* instrument
        -int quantity
        -double price
        -string timestamp
    }
    class Order {
        <<abstract>>
    }

    TradingPlatform "1" o-- "*" Client
    TradingPlatform "1" o-- "*" Instrument
    TradingPlatform "1" o-- "*" Trade
    TradingPlatform "1" *-- "*" OrderBook
    OrderBook "1" o-- "*" Order : owns
    OrderBook --> Instrument
    Client "1" *-- "1" Portfolio
    Portfolio "1" *-- "*" Position
    Position --> Instrument
    Order --> Client
    Order --> Instrument
    Trade --> Client : buyer/seller
    Trade --> Instrument
```

## ASCII fallback (required class hierarchy)

```
Order (abstract)
├── MarketOrder
│     ├── MarketBuyOrder
│     └── MarketSellOrder
└── LimitOrder
      ├── LimitBuyOrder
      └── LimitSellOrder
```

## Legend
- `*` after a method = pure virtual.
- `o--` = aggregation (points to objects it does not destroy, e.g. `Order -> Client`).
- `*--` = composition (owns the lifetime, e.g. `TradingPlatform *-- OrderBook`).
- `-->` = association via pointer/reference.
