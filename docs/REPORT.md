# Mini Trading Platform — Project Report

> Source for the PDF deliverable (2–5 pages). Export to PDF with any Markdown
> tool, e.g. VS Code "Markdown PDF" extension, or:
> `pandoc docs/REPORT.md -o REPORT.pdf`

---

## 1. Introduction

This project implements a simplified electronic trading platform in C++17.
Several clients can trade financial instruments by submitting market and limit
orders. The system maintains a price/time-priority order book per instrument,
matches compatible orders (including **partial fills**), records trades, and
keeps client cash balances and portfolios consistent at all times. The whole
application is driven by an interactive console menu.

---

## 2. Architecture description

The code is organised around a single facade class, `TradingPlatform`, that
owns the entire domain and exposes the operations the user interface calls.

| Layer | Classes | Responsibility |
|-------|---------|----------------|
| UI | `main.cpp` | menu loop, input parsing, output formatting |
| Facade | `TradingPlatform` | owns clients/instruments/books/trades, validation, lookups |
| Matching | `OrderBook` | sorting and the matching engine with partial fills |
| Orders | `Order` + 6 subclasses | polymorphic order representation |
| Accounts | `Client`, `Portfolio`, `Position` | cash and holdings, P/L |
| Value types | `Instrument`, `Trade` | tradable asset and executed trade |
| Errors | `Exceptions.h` | five custom exception types |

**Control flow of a typical operation (place + match):**

1. `main` reads a menu choice and calls `TradingPlatform::placeOrder(...)`.
2. The platform performs **pre-trade validation** (enough cash for a buy,
   enough shares for a sell); on failure it throws a custom exception.
3. A concrete `Order` subclass is allocated and stored in the matching
   `OrderBook` (which sorts bids high→low and asks low→high).
4. `TradingPlatform::matchAll()` asks each book to `match()`. While the best
   bid ≥ best ask, a `Trade` is created, cash and portfolios are updated, and
   filled orders are removed; partially filled orders remain active.

Each class is a separate compilation unit (`.h` + `.cpp`), so the build is
modular and incremental.

---

## 3. Design decisions

- **Polymorphism through `Order*`.** `Order` is abstract with pure-virtual
  `isBuy()`, `isMarket()`, `matchPrice()`, `typeName()` and `print()`. Market
  orders return sentinel match prices (`+1e12` for buys, `0` for sells) so the
  same comparison `bid.matchPrice() >= ask.matchPrice()` works for both market
  and limit orders. The order book stores and manipulates only base pointers.

- **Average price & realized P/L in `Position`.** A buy is applied with
  `operator+=(Lot)` which recomputes the weighted average price; a sell uses
  `operator-=(Lot)` which locks in realized P/L as `(sellPrice - avgPrice) * qty`.
  Unrealized P/L is computed live from the instrument's current market price.

- **Execution price = passive limit price.** When orders cross, the trade
  executes at the resting (passive) order's limit, giving the aggressor price
  improvement — a realistic and deterministic rule. If both sides are market
  orders, the instrument's last market price is used.

- **Ownership and memory.** `TradingPlatform` owns clients, instruments and
  trades; each `OrderBook` owns its resting orders and deletes them when filled
  or on destruction. Books are stored by value in a `std::map` keyed by symbol,
  so `OrderBook` is made move-only to keep ownership safe.

- **No hardcoded scenario.** `main()` only initialises the platform and runs
  the menu. The "Load sample data" entry is an *optional, user-triggered*
  helper, not an automatic demonstration.

- **Defensive validation.** Negative balances are impossible (`Client::debit`
  throws), quantities and prices are validated in the order constructors, and
  the matching engine re-checks cash/shares at execution time as a safety net.

---

## 4. Mandatory C++ concepts

| Concept | Where / how |
|---------|-------------|
| **Inheritance** | `Order → MarketOrder/LimitOrder → {Market,Limit}{Buy,Sell}Order` |
| **Polymorphism** | virtual dispatch via `Order*` in `OrderBook::match` and `operator<<` |
| **Operator overloading** | `<<` (Instrument, Client, Position, Portfolio, Order, Trade, OrderBook); `==` (Instrument, Client, Order); `<` (Instrument, Order); `+=`/`-=` (Position) |
| **Pointers** | `Order→Client`, `Order→Instrument`, `Trade→Client/Instrument`, `Position→Instrument`, owning `vector<Order*>` |
| **References** | `Client::getPortfolio()`, `TradingPlatform::findClient()`, all `operator<<`/`Lot` parameters |
| **Exception handling** | 5 custom exceptions in `Exceptions.h`, thrown by validation, caught polymorphically in `main` |
| **STL containers** | `std::vector` (clients, instruments, orders, positions, trades), `std::map` (order books) |
| **Separate compilation** | one `.h` + `.cpp` per class |

---

## 5. Screenshots

> Replace the placeholders below with screenshots of your terminal when
> exporting the PDF. A ready-to-run session is in `docs/demo_session.txt`.

**5.1 — Order book before matching**
```
===== Order book: AAPL (Apple Inc.) =====
  -- BUY side (highest first) --
    Order #  1 | LIMIT BUY   |   Alice Martin |  100/100 AAPL @ 150.00
  -- SELL side (lowest first) --
    Order #  2 | LIMIT SELL  |   Bob Da Silva |   40/40 AAPL @ 149.00
```

**5.2 — Trade generated (partial fill: 40 of 100 shares)**
```
Trade #  1 | 2026-05-29 12:24:03 | AAPL | qty 40 @ 149.00 | buyer: Alice Martin | seller: Bob Da Silva
```

**5.3 — Portfolios & P/L after the trade**
```
Client #1 - Alice Martin   Cash 94040.00  Portfolio 5960.00  Total 100000.00
    AAPL | qty 40  | avg 149.00 | unreal P/L 0.00    | real P/L 0.00
Client #2 - Bob Da Silva   Cash 55960.00  Portfolio 23840.00 Total 79800.00
    AAPL | qty 160 | avg 140.00 | unreal P/L 1440.00 | real P/L 360.00
```

---

## 6. Build & run

```bash
# Linux / macOS / MSYS2
make run

# Windows (cmd)
build.bat
bin\trading.exe
```

See `README.md` for full details.

---

## 7. Conclusion

The platform demonstrates all required C++ concepts in a coherent domain.
The clean separation between the facade, the matching engine and the account
model makes the system easy to extend — for example with new order types
(stop orders), a richer matching policy, or persistence — without touching the
user interface.
