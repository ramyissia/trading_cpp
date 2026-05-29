# Mini Trading Platform (C++)

A console-based electronic trading platform: multiple clients trade financial
instruments by placing buy / sell orders (market and limit). The platform
manages clients, instruments, portfolios, order books, order matching with
partial fills, trades and reports.

The project ships with **two front-ends that share the exact same C++ core**
(`TradingPlatform` and all the domain classes):

1. **Terminal UI** (`bin/trading`) — an interactive text menu.
2. **Web UI** (`bin/trading_web`) — a graphical single-page interface served by
   a tiny built-in HTTP server (Winsock, no external dependency) and opened in
   your browser.

Everything is driven through the menu / the web forms — no functionality is
hardcoded in `main()`. The evaluator can test every feature without modifying
the source code.

---

## 1. Build instructions

The project is plain C++17 with no external dependencies. Sources live in
`src/`, each class is split into a `.h`/`.cpp` pair (separate compilation
units).

### Windows (MSYS2 / MinGW g++)
```bat
build.bat
```
This produces **both** `bin\trading.exe` (console) and `bin\trading_web.exe`
(web). Then run either:
```bat
bin\trading.exe          REM console menu
bin\trading_web.exe      REM web UI, then open http://localhost:8080
```

### Any platform with make + g++
```bash
make            # builds both front-ends
make run        # builds + runs the console app
make run-web    # builds + runs the web server
make terminal   # console only
make web        # web only
make clean      # removes build artifacts
```

### Manual build (two separate mains, do not mix them)
```bash
CORE="src/Instrument.cpp src/Position.cpp src/Portfolio.cpp src/Client.cpp \
      src/Order.cpp src/Trade.cpp src/OrderBook.cpp src/TradingPlatform.cpp"
g++ -std=c++17 -Wall -Wextra -Isrc $CORE src/main.cpp     -o bin/trading
g++ -std=c++17 -Wall -Wextra -Isrc $CORE src/web_main.cpp -o bin/trading_web -lws2_32
```

---

## 2a. Web UI (graphical)

Run `bin/trading_web` (or `make run-web`). It starts a local HTTP server and
opens your browser automatically. If port 8080 is busy it falls back to the
next free port (8090, 8123, ...) — the exact URL is printed in the console.

The page has a left control panel (load sample data, create client, create
instrument, deposit, place order, run matching) and a live dashboard on the
right showing the order books, clients & portfolios (with realized /
unrealized P/L), the trade blotter and the trading report. Every action
refreshes the dashboard instantly; validation errors are shown as a banner.

> The web UI is just an alternative skin: it calls the *same*
> `TradingPlatform` methods as the console app through a small JSON API.

## 2b. How to use (console menu)

```
 1) Create client                     7) Display trades
 2) Create instrument                 8) Display clients & portfolios
 3) Deposit cash                      9) Display instruments
 4) Place order (market/limit)       10) Trading report
 5) Display order book               11) Load sample data (optional helper)
 6) Execute order matching            0) Quit
```

### Suggested walkthrough
1. `11` — load sample data (3 clients, 4 instruments, 2 crossing AAPL orders).
2. `5` then `AAPL` — view the order book (bids high→low, asks low→high).
3. `6` then `2` — run the matching engine on all instruments.
4. `7` — see the generated trade (40 AAPL @ 149, a **partial fill** of the
   100-share buy order).
5. `8` — see cash balances and portfolios updated, including realized and
   unrealized P/L.
6. `10` — trading report (number of trades, volume, most traded symbol).

You can also build everything by hand from the menu (options 1–4) without ever
loading the sample data. A scripted demo session is provided in
[docs/demo_session.txt](docs/demo_session.txt):
```bash
bin/trading < docs/demo_session.txt   # (use trading.exe on Windows)
```

---

## 3. Project structure

```
projet_c++/
├── src/
│   ├── Exceptions.h          custom exception hierarchy
│   ├── Instrument.h/.cpp     tradable asset (symbol, name, price)
│   ├── Position.h/.cpp       one holding (qty, avg price, realized P/L)
│   ├── Portfolio.h/.cpp      set of positions of a client
│   ├── Client.h/.cpp         trader: id, name, cash, portfolio
│   ├── Order.h/.cpp          abstract Order + 6 derived classes
│   ├── Trade.h/.cpp          executed trade record
│   ├── OrderBook.h/.cpp      per-instrument book + matching engine
│   ├── TradingPlatform.h/.cpp central facade (clients, books, trades)
│   ├── main.cpp              console front-end: interactive menu
│   └── web_main.cpp          web front-end: HTTP server + single-page UI
├── docs/
│   ├── UML.md                UML class diagram + concept mapping
│   ├── REPORT.md             architecture & design report (PDF source)
│   └── demo_session.txt      scripted input for a quick demo
├── Makefile
├── build.bat
└── README.md
```

---

## 4. Mandatory C++ concepts — where to find them

| Concept                     | Location |
|-----------------------------|----------|
| Inheritance                 | `Order` → `MarketOrder`/`LimitOrder` → 4 leaf order classes |
| Polymorphism                | virtual `isBuy/isMarket/matchPrice/typeName/print`, used via `Order*` in `OrderBook` |
| Operator overloading        | `<<` (all displayable types), `==` (Instrument, Client, Order), `<` (Instrument, Order), `+=`/`-=` (Position) |
| Pointers                    | `Order*`, `Trade*`, `Position`→`Instrument*`, relationships in `OrderBook`/`TradingPlatform` |
| References                  | `getPortfolio()`, `findClient()`, `operator<<` params, `Lot&` |
| Exception handling          | `Exceptions.h` (5 custom types) thrown by validation, caught in `main` |
| STL containers              | `std::vector`, `std::map` (order books keyed by symbol) |
| Separate compilation units  | every class is a `.h` + `.cpp` pair |
```
```
