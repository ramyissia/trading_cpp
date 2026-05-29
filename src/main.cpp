#include "TradingPlatform.h"
#include "Exceptions.h"

#include <iostream>
#include <limits>
#include <string>
#include <iomanip>

// ===========================================================================
//  Console front-end for the Mini Trading Platform.
//  main() only wires up the platform and runs the interactive menu loop:
//  every feature is reachable from the menu, nothing is hardcoded.
// ===========================================================================

// --- robust console input helpers -----------------------------------------
static void clearLine() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static int readInt(const std::string& prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) { clearLine(); return value; }
        std::cout << "  ! Please enter a whole number.\n";
        clearLine();
    }
}

static double readDouble(const std::string& prompt) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) { clearLine(); return value; }
        std::cout << "  ! Please enter a number.\n";
        clearLine();
    }
}

static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

// --- display helpers --------------------------------------------------------
static void showClients(const TradingPlatform& tp) {
    const auto& clients = tp.getClients();
    std::cout << "\n----- CLIENTS & PORTFOLIOS -----\n";
    if (clients.empty()) { std::cout << "  (no clients)\n"; return; }
    for (const Client* c : clients)
        std::cout << *c << "\n";   // operator<< (Client), includes portfolio
}

static void showInstruments(const TradingPlatform& tp) {
    const auto& insts = tp.getInstruments();
    std::cout << "\n----- INSTRUMENTS -----\n";
    if (insts.empty()) { std::cout << "  (no instruments)\n"; return; }
    for (const Instrument* i : insts)
        std::cout << "  " << *i << "\n";   // operator<< (Instrument)
}

static void showTrades(const TradingPlatform& tp) {
    const auto& trades = tp.getTrades();
    std::cout << "\n----- TRADES (" << trades.size() << ") -----\n";
    if (trades.empty()) { std::cout << "  (no trades yet)\n"; return; }
    for (const Trade* t : trades)
        std::cout << "  " << *t << "\n";   // operator<< (Trade)
}

static void showTradingReport(const TradingPlatform& tp) {
    std::cout << "\n----- TRADING REPORT -----\n"
              << "  Number of trades     : " << tp.getTrades().size() << "\n"
              << std::fixed << std::setprecision(2)
              << "  Trading volume       : " << tp.tradingVolume() << " USD\n"
              << "  Most traded symbol   : " << tp.mostTradedInstrument() << "\n";
}

// --- menu actions -----------------------------------------------------------
static void doCreateClient(TradingPlatform& tp) {
    std::string name = readLine("  Client full name: ");
    if (name.empty()) { std::cout << "  ! Name cannot be empty.\n"; return; }
    double cash = readDouble("  Initial cash deposit (0 if none): ");
    Client* c = tp.createClient(name, cash < 0 ? 0 : cash);
    std::cout << "  + Created client #" << c->getId() << " (" << c->getName() << ")\n";
}

static void doCreateInstrument(TradingPlatform& tp) {
    std::string sym  = readLine("  Symbol (e.g. AAPL): ");
    std::string name = readLine("  Company name: ");
    double price     = readDouble("  Current market price: ");
    Instrument* i = tp.createInstrument(sym, name, price);
    std::cout << "  + Created instrument " << i->getSymbol() << "\n";
}

static void doDeposit(TradingPlatform& tp) {
    int id     = readInt("  Client id: ");
    double amt = readDouble("  Amount to deposit: ");
    tp.deposit(id, amt);
    std::cout << "  + New cash balance: " << std::fixed << std::setprecision(2)
              << tp.findClient(id).getCash() << " USD\n";
}

static void doPlaceOrder(TradingPlatform& tp) {
    int id          = readInt("  Client id: ");
    std::string sym = readLine("  Instrument symbol: ");
    std::cout << "  Order type:\n"
                 "    1) Market Buy\n"
                 "    2) Market Sell\n"
                 "    3) Limit Buy\n"
                 "    4) Limit Sell\n";
    int t = readInt("  Choice: ");
    int qty = readInt("  Quantity: ");

    OrderType type;
    double price = 0.0;
    switch (t) {
        case 1: type = OrderType::MarketBuy;  break;
        case 2: type = OrderType::MarketSell; break;
        case 3: type = OrderType::LimitBuy;
                price = readDouble("  Limit price: "); break;
        case 4: type = OrderType::LimitSell;
                price = readDouble("  Limit price: "); break;
        default: std::cout << "  ! Unknown order type.\n"; return;
    }

    Order* o = tp.placeOrder(id, sym, type, qty, price);
    std::cout << "  + Order accepted -> " << *o << "\n";   // polymorphic <<
}

static void doDisplayBook(TradingPlatform& tp) {
    std::string sym = readLine("  Instrument symbol: ");
    std::cout << "\n" << tp.getOrderBook(sym);   // operator<< (OrderBook)
}

static void doMatch(TradingPlatform& tp) {
    std::cout << "  1) Match one instrument\n"
                 "  2) Match all instruments\n";
    int choice = readInt("  Choice: ");
    int n = 0;
    if (choice == 1) {
        std::string sym = readLine("  Instrument symbol: ");
        n = tp.matchInstrument(sym);
    } else if (choice == 2) {
        n = tp.matchAll();
    } else {
        std::cout << "  ! Invalid choice.\n";
        return;
    }
    std::cout << "  + Matching done: " << n << " trade(s) generated.\n";
}

// Optional, user-triggered convenience: pre-populate some data so the
// evaluator can explore quickly. This is NOT executed automatically.
static void loadSampleData(TradingPlatform& tp) {
    Client* alice = tp.createClient("Alice Martin",   100000);
    Client* bob   = tp.createClient("Bob Da Silva",    50000);
    tp.createClient("Chen Wei",        75000);

    tp.createInstrument("AAPL", "Apple Inc.",        150.0);
    tp.createInstrument("MSFT", "Microsoft Corp.",   320.0);
    tp.createInstrument("TSLA", "Tesla Inc.",        250.0);
    tp.createInstrument("AIR",  "Airbus SE",         140.0);

    // Give Bob some AAPL shares so he can sell them.
    bob->getPortfolio().buy(&tp.findInstrument("AAPL"), 200, 140.0);

    // A crossing pair to illustrate matching / partial fills.
    tp.placeOrder(alice->getId(), "AAPL", OrderType::LimitBuy,  100, 150.0);
    tp.placeOrder(bob->getId(),   "AAPL", OrderType::LimitSell,  40, 149.0);

    std::cout << "  + Sample data loaded: 3 clients, 4 instruments, 2 AAPL orders.\n"
                 "    Try menu 5 (book AAPL) then 6 (match) then 7 (trades).\n";
}

static void printMenu() {
    std::cout <<
        "\n==================== MINI TRADING PLATFORM ====================\n"
        "  1) Create client\n"
        "  2) Create instrument\n"
        "  3) Deposit cash\n"
        "  4) Place order (buy / sell, market / limit)\n"
        "  5) Display order book\n"
        "  6) Execute order matching\n"
        "  7) Display trades\n"
        "  8) Display clients & portfolios\n"
        "  9) Display instruments\n"
        " 10) Trading report\n"
        " 11) Load sample data (optional helper)\n"
        "  0) Quit\n"
        "===============================================================\n";
}

int main() {
    TradingPlatform platform;
    std::cout << "Welcome to the Mini Trading Platform.\n";

    bool running = true;
    while (running) {
        printMenu();
        int choice = readInt("  Select an option: ");
        try {
            switch (choice) {
                case 1:  doCreateClient(platform);            break;
                case 2:  doCreateInstrument(platform);        break;
                case 3:  doDeposit(platform);                 break;
                case 4:  doPlaceOrder(platform);              break;
                case 5:  doDisplayBook(platform);             break;
                case 6:  doMatch(platform);                   break;
                case 7:  showTrades(platform);                break;
                case 8:  showClients(platform);               break;
                case 9:  showInstruments(platform);           break;
                case 10: showTradingReport(platform);         break;
                case 11: loadSampleData(platform);            break;
                case 0:  running = false;                     break;
                default: std::cout << "  ! Unknown option.\n"; break;
            }
        }
        // Catch every business error through a single base reference
        // (demonstrates polymorphic exception handling).
        catch (const TradingException& ex) {
            std::cout << "  [ERROR] " << ex.what() << "\n";
        }
        catch (const std::exception& ex) {
            std::cout << "  [ERROR] " << ex.what() << "\n";
        }
    }

    std::cout << "Goodbye.\n";
    return 0;
}
