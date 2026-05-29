// ===========================================================================
//  Web front-end for the Mini Trading Platform.
//
//  A tiny self-contained HTTP server (Winsock, no external dependency) reuses
//  the SAME TradingPlatform core as the console app and serves a single-page
//  graphical interface in the browser. The terminal version (main.cpp) stays
//  available; this is just an alternative, friendlier UI for testing.
//
//  Build (Windows / MSYS2 g++):
//      g++ -std=c++17 src\\*core*.cpp web_main.cpp -o bin\\trading_web.exe -lws2_32
//  (the Makefile / build.bat handle this automatically)
// ===========================================================================

#include "TradingPlatform.h"
#include "Exceptions.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

#include <string>
#include <sstream>
#include <map>
#include <iostream>
#include <cstdlib>

#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")   // auto-link with MSVC; g++ uses -lws2_32
#endif

// Candidate ports, tried in order until one is free.
static const int PORT_CANDIDATES[] = {8080, 8090, 8123, 8420, 8765, 9000, 9090};

// --------------------------------------------------------------------------
//  Small helpers: JSON escaping, URL decoding, query parsing.
// --------------------------------------------------------------------------
static std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;      break;
        }
    }
    return out;
}

static std::string urlDecode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            int hi = std::isxdigit((unsigned char)s[i + 1]) ? std::stoi(s.substr(i + 1, 1), nullptr, 16) : 0;
            int lo = std::isxdigit((unsigned char)s[i + 2]) ? std::stoi(s.substr(i + 2, 1), nullptr, 16) : 0;
            out += static_cast<char>(hi * 16 + lo);
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

static std::map<std::string, std::string> parseQuery(const std::string& body) {
    std::map<std::string, std::string> params;
    std::stringstream ss(body);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        auto eq = pair.find('=');
        if (eq == std::string::npos) continue;
        params[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
    }
    return params;
}

static std::string getParam(const std::map<std::string, std::string>& p,
                            const std::string& key, const std::string& def = "") {
    auto it = p.find(key);
    return it == p.end() ? def : it->second;
}

// --------------------------------------------------------------------------
//  JSON snapshot of the whole platform state.
// --------------------------------------------------------------------------
static std::string buildStateJson(TradingPlatform& tp) {
    std::ostringstream os;
    os << "{";

    // clients
    os << "\"clients\":[";
    const auto& clients = tp.getClients();
    for (size_t ci = 0; ci < clients.size(); ++ci) {
        const Client* c = clients[ci];
        if (ci) os << ",";
        os << "{\"id\":" << c->getId()
           << ",\"name\":\"" << jsonEscape(c->getName()) << "\""
           << ",\"cash\":" << c->getCash()
           << ",\"portfolioValue\":" << c->portfolioValue()
           << ",\"total\":" << c->totalAccountValue()
           << ",\"positions\":[";
        const auto& positions = c->getPortfolio().getPositions();
        bool first = true;
        for (const Position& p : positions) {
            if (p.getQuantity() <= 0) continue;
            if (!first) os << ",";
            first = false;
            os << "{\"symbol\":\"" << jsonEscape(p.getInstrument()->getSymbol()) << "\""
               << ",\"qty\":" << p.getQuantity()
               << ",\"avg\":" << p.getAvgPrice()
               << ",\"mktValue\":" << p.marketValue()
               << ",\"unrealized\":" << p.unrealizedPL()
               << ",\"realized\":" << p.getRealizedPL() << "}";
        }
        os << "]}";
    }
    os << "],";

    // instruments
    os << "\"instruments\":[";
    const auto& insts = tp.getInstruments();
    for (size_t i = 0; i < insts.size(); ++i) {
        if (i) os << ",";
        os << "{\"symbol\":\"" << jsonEscape(insts[i]->getSymbol()) << "\""
           << ",\"name\":\"" << jsonEscape(insts[i]->getCompanyName()) << "\""
           << ",\"price\":" << insts[i]->getMarketPrice() << "}";
    }
    os << "],";

    // order books
    auto emitOrder = [&](std::ostream& o, const Order* ord) {
        o << "{\"id\":" << ord->getId()
          << ",\"type\":\"" << jsonEscape(ord->typeName()) << "\""
          << ",\"client\":\"" << jsonEscape(ord->getClient()->getName()) << "\""
          << ",\"qty\":" << ord->getQuantity()
          << ",\"orig\":" << ord->getOriginalQty()
          << ",\"market\":" << (ord->isMarket() ? "true" : "false")
          << ",\"price\":" << (ord->isMarket() ? std::string("null")
                                               : std::to_string(ord->matchPrice()))
          << "}";
    };
    os << "\"books\":[";
    for (size_t i = 0; i < insts.size(); ++i) {
        if (i) os << ",";
        const OrderBook& book = tp.getOrderBook(insts[i]->getSymbol());
        os << "{\"symbol\":\"" << jsonEscape(insts[i]->getSymbol()) << "\",\"buys\":[";
        const auto& buys = book.getBuyOrders();
        for (size_t b = 0; b < buys.size(); ++b) { if (b) os << ","; emitOrder(os, buys[b]); }
        os << "],\"sells\":[";
        const auto& sells = book.getSellOrders();
        for (size_t s = 0; s < sells.size(); ++s) { if (s) os << ","; emitOrder(os, sells[s]); }
        os << "]}";
    }
    os << "],";

    // trades
    os << "\"trades\":[";
    const auto& trades = tp.getTrades();
    for (size_t i = 0; i < trades.size(); ++i) {
        const Trade* t = trades[i];
        if (i) os << ",";
        os << "{\"id\":" << t->getId()
           << ",\"time\":\"" << jsonEscape(t->getTimestamp()) << "\""
           << ",\"symbol\":\"" << jsonEscape(t->getInstrument()->getSymbol()) << "\""
           << ",\"qty\":" << t->getQuantity()
           << ",\"price\":" << t->getPrice()
           << ",\"buyer\":\"" << jsonEscape(t->getBuyer()->getName()) << "\""
           << ",\"seller\":\"" << jsonEscape(t->getSeller()->getName()) << "\"}";
    }
    os << "],";

    // report
    os << "\"report\":{\"numTrades\":" << trades.size()
       << ",\"volume\":" << tp.tradingVolume()
       << ",\"mostTraded\":\"" << jsonEscape(tp.mostTradedInstrument()) << "\"}";

    os << "}";
    return os.str();
}

// Wrap any action result/error in a tiny JSON envelope and append fresh state.
static std::string okEnvelope(TradingPlatform& tp, const std::string& msg) {
    return "{\"ok\":true,\"message\":\"" + jsonEscape(msg) + "\",\"state\":"
           + buildStateJson(tp) + "}";
}
static std::string errEnvelope(TradingPlatform& tp, const std::string& msg) {
    return "{\"ok\":false,\"message\":\"" + jsonEscape(msg) + "\",\"state\":"
           + buildStateJson(tp) + "}";
}

// --------------------------------------------------------------------------
//  Sample data loader (same as the console helper).
// --------------------------------------------------------------------------
static void loadSampleData(TradingPlatform& tp) {
    Client* alice = tp.createClient("Alice Martin", 100000);
    Client* bob   = tp.createClient("Bob Da Silva",  50000);
    tp.createClient("Chen Wei", 75000);
    tp.createInstrument("AAPL", "Apple Inc.",      150.0);
    tp.createInstrument("MSFT", "Microsoft Corp.", 320.0);
    tp.createInstrument("TSLA", "Tesla Inc.",      250.0);
    tp.createInstrument("AIR",  "Airbus SE",       140.0);
    bob->getPortfolio().buy(&tp.findInstrument("AAPL"), 200, 140.0);
    tp.placeOrder(alice->getId(), "AAPL", OrderType::LimitBuy,  100, 150.0);
    tp.placeOrder(bob->getId(),   "AAPL", OrderType::LimitSell,  40, 149.0);
}

// --------------------------------------------------------------------------
//  Request routing. Returns the response body; sets contentType.
// --------------------------------------------------------------------------
static std::string handleApi(TradingPlatform& tp, const std::string& path,
                             const std::map<std::string, std::string>& p) {
    try {
        if (path == "/api/state") {
            return okEnvelope(tp, "");
        }
        if (path == "/api/sample") {
            if (!tp.getClients().empty() || !tp.getInstruments().empty())
                return errEnvelope(tp, "Sample data can only be loaded on an empty platform.");
            loadSampleData(tp);
            return okEnvelope(tp, "Sample data loaded.");
        }
        if (path == "/api/client") {
            std::string name = getParam(p, "name");
            if (name.empty()) return errEnvelope(tp, "Name is required.");
            double cash = std::atof(getParam(p, "cash", "0").c_str());
            Client* c = tp.createClient(name, cash < 0 ? 0 : cash);
            return okEnvelope(tp, "Created client #" + std::to_string(c->getId()) + " " + c->getName());
        }
        if (path == "/api/instrument") {
            std::string sym  = getParam(p, "symbol");
            std::string name = getParam(p, "name");
            if (sym.empty() || name.empty()) return errEnvelope(tp, "Symbol and name are required.");
            double price = std::atof(getParam(p, "price", "0").c_str());
            tp.createInstrument(sym, name, price);
            return okEnvelope(tp, "Created instrument " + sym);
        }
        if (path == "/api/deposit") {
            int id = std::atoi(getParam(p, "id").c_str());
            double amt = std::atof(getParam(p, "amount").c_str());
            tp.deposit(id, amt);
            return okEnvelope(tp, "Deposited " + getParam(p, "amount") + " to client #" + getParam(p, "id"));
        }
        if (path == "/api/order") {
            int id = std::atoi(getParam(p, "client").c_str());
            std::string sym = getParam(p, "symbol");
            std::string ts  = getParam(p, "type");
            int qty = std::atoi(getParam(p, "qty").c_str());
            double price = std::atof(getParam(p, "price", "0").c_str());
            OrderType type;
            if      (ts == "marketBuy")  type = OrderType::MarketBuy;
            else if (ts == "marketSell") type = OrderType::MarketSell;
            else if (ts == "limitBuy")   type = OrderType::LimitBuy;
            else if (ts == "limitSell")  type = OrderType::LimitSell;
            else return errEnvelope(tp, "Unknown order type.");
            Order* o = tp.placeOrder(id, sym, type, qty, price);
            return okEnvelope(tp, "Order #" + std::to_string(o->getId()) + " accepted.");
        }
        if (path == "/api/match") {
            std::string sym = getParam(p, "symbol", "ALL");
            int n = (sym == "ALL") ? tp.matchAll() : tp.matchInstrument(sym);
            return okEnvelope(tp, "Matching done: " + std::to_string(n) + " trade(s) generated.");
        }
        return errEnvelope(tp, "Unknown endpoint.");
    }
    catch (const std::exception& ex) {
        return errEnvelope(tp, ex.what());
    }
}

// --------------------------------------------------------------------------
//  The single-page UI (HTML + CSS + JS), served at "/".
// --------------------------------------------------------------------------
static const char* INDEX_HTML = R"PAGE(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mini Trading Platform</title>
<style>
:root{--bg:#0d1117;--panel:#161b22;--line:#30363d;--txt:#c9d1d9;--mut:#8b949e;
--acc:#2f81f7;--green:#3fb950;--red:#f85149;--gold:#d29922}
*{box-sizing:border-box}
body{margin:0;font-family:Segoe UI,Roboto,Arial,sans-serif;background:var(--bg);color:var(--txt)}
header{padding:16px 24px;border-bottom:1px solid var(--line);display:flex;align-items:center;gap:16px}
header h1{font-size:18px;margin:0}
header .badge{font-size:12px;color:var(--mut)}
#flash{margin-left:auto;font-size:13px;padding:6px 12px;border-radius:6px;min-height:18px}
.flash-ok{background:#10331c;color:var(--green)}
.flash-err{background:#3a1416;color:var(--red)}
.wrap{display:grid;grid-template-columns:320px 1fr;gap:16px;padding:16px 24px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:14px;margin-bottom:16px}
.card h2{font-size:13px;text-transform:uppercase;letter-spacing:.5px;color:var(--mut);margin:0 0 10px}
label{display:block;font-size:12px;color:var(--mut);margin:8px 0 3px}
input,select{width:100%;padding:7px 8px;background:#0d1117;border:1px solid var(--line);
border-radius:6px;color:var(--txt);font-size:13px}
button{cursor:pointer;border:1px solid var(--line);background:#21262d;color:var(--txt);
padding:8px 12px;border-radius:6px;font-size:13px;margin-top:10px}
button:hover{border-color:var(--acc)}
button.primary{background:var(--acc);border-color:var(--acc);color:#fff}
button.full{width:100%}
.row{display:flex;gap:8px}.row>*{flex:1}
table{width:100%;border-collapse:collapse;font-size:12.5px}
th,td{text-align:left;padding:6px 8px;border-bottom:1px solid var(--line)}
th{color:var(--mut);font-weight:600}
.num{text-align:right;font-variant-numeric:tabular-nums}
.pos{color:var(--green)}.neg{color:var(--red)}
.tag{font-size:11px;padding:2px 6px;border-radius:4px}
.buy{background:#10331c;color:var(--green)}.sell{background:#3a1416;color:var(--red)}
.book{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.book h4{margin:4px 0;font-size:12px;color:var(--mut)}
.muted{color:var(--mut);font-size:12px}
.sym{font-weight:700;color:var(--gold)}
small.hint{color:var(--mut);font-size:11px}
</style></head>
<body>
<header>
  <h1>Mini Trading Platform</h1>
  <span class="badge">web UI &middot; same C++ core as the terminal app</span>
  <div id="flash"></div>
</header>
<div class="wrap">
  <div class="left">
    <div class="card">
      <h2>Quick start</h2>
      <button class="primary full" onclick="api('/api/sample')">Load sample data</button>
      <small class="hint">3 clients, 4 instruments, 2 crossing AAPL orders.</small>
    </div>

    <div class="card">
      <h2>Create client</h2>
      <label>Full name</label><input id="cName" placeholder="Alice Martin">
      <label>Initial cash</label><input id="cCash" type="number" value="100000">
      <button class="full" onclick="api('/api/client',{name:v('cName'),cash:v('cCash')})">Create client</button>
    </div>

    <div class="card">
      <h2>Create instrument</h2>
      <label>Symbol</label><input id="iSym" placeholder="AAPL">
      <label>Company name</label><input id="iName" placeholder="Apple Inc.">
      <label>Market price</label><input id="iPrice" type="number" value="150">
      <button class="full" onclick="api('/api/instrument',{symbol:v('iSym'),name:v('iName'),price:v('iPrice')})">Create instrument</button>
    </div>

    <div class="card">
      <h2>Deposit cash</h2>
      <div class="row">
        <div><label>Client id</label><input id="dId" type="number" value="1"></div>
        <div><label>Amount</label><input id="dAmt" type="number" value="10000"></div>
      </div>
      <button class="full" onclick="api('/api/deposit',{id:v('dId'),amount:v('dAmt')})">Deposit</button>
    </div>

    <div class="card">
      <h2>Place order</h2>
      <div class="row">
        <div><label>Client id</label><input id="oId" type="number" value="1"></div>
        <div><label>Symbol</label><input id="oSym" placeholder="AAPL"></div>
      </div>
      <label>Type</label>
      <select id="oType" onchange="togglePrice()">
        <option value="limitBuy">Limit Buy</option>
        <option value="limitSell">Limit Sell</option>
        <option value="marketBuy">Market Buy</option>
        <option value="marketSell">Market Sell</option>
      </select>
      <div class="row">
        <div><label>Quantity</label><input id="oQty" type="number" value="100"></div>
        <div id="priceBox"><label>Limit price</label><input id="oPrice" type="number" value="150"></div>
      </div>
      <button class="primary full" onclick="placeOrder()">Submit order</button>
    </div>

    <div class="card">
      <h2>Matching engine</h2>
      <div class="row">
        <input id="mSym" placeholder="symbol (blank = all)">
        <button onclick="match()">Run match</button>
      </div>
    </div>
  </div>

  <div class="right">
    <div class="card">
      <h2>Order books</h2>
      <div id="books"></div>
    </div>
    <div class="card">
      <h2>Clients &amp; portfolios</h2>
      <div id="clients"></div>
    </div>
    <div class="card">
      <h2>Trades</h2>
      <div id="trades"></div>
    </div>
    <div class="card">
      <h2>Trading report</h2>
      <div id="report"></div>
    </div>
  </div>
</div>

<script>
const $=id=>document.getElementById(id);
const v=id=>$(id).value;
const money=n=>Number(n).toLocaleString('en-US',{minimumFractionDigits:2,maximumFractionDigits:2});
const cls=n=>n>0?'pos':(n<0?'neg':'');

function togglePrice(){
  const t=v('oType');
  $('priceBox').style.display=(t==='marketBuy'||t==='marketSell')?'none':'block';
}
function flash(msg,ok){
  const f=$('flash'); if(!msg){f.textContent='';f.className='';return;}
  f.textContent=msg; f.className=ok?'flash-ok':'flash-err';
}
function form(obj){
  return Object.entries(obj||{}).map(([k,x])=>encodeURIComponent(k)+'='+encodeURIComponent(x)).join('&');
}
async function api(path,body){
  const res=await fetch(path,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:form(body)});
  const data=await res.json();
  if(data.message)flash(data.message,data.ok);
  render(data.state);
}
function placeOrder(){
  api('/api/order',{client:v('oId'),symbol:v('oSym'),type:v('oType'),qty:v('oQty'),price:v('oPrice')});
}
function match(){ api('/api/match',{symbol:v('mSym').trim()||'ALL'}); }

function render(s){
  if(!s)return;
  // order books
  let bh='';
  if(!s.books.length)bh='<p class="muted">No instruments yet.</p>';
  s.books.forEach(b=>{
    const side=(arr,kind)=>{
      if(!arr.length)return '<p class="muted">none</p>';
      return '<table><tr><th>#</th><th>Client</th><th class="num">Qty</th><th class="num">Price</th></tr>'+
        arr.map(o=>`<tr><td>${o.id}</td><td>${o.client}</td><td class="num">${o.qty}/${o.orig}</td>`+
        `<td class="num">${o.market?'MKT':money(o.price)}</td></tr>`).join('')+'</table>';
    };
    bh+=`<div style="margin-bottom:14px"><div class="sym">${b.symbol}</div><div class="book">`+
        `<div><h4 class="pos">BIDS (buy)</h4>${side(b.buys)}</div>`+
        `<div><h4 class="neg">ASKS (sell)</h4>${side(b.sells)}</div></div></div>`;
  });
  $('books').innerHTML=bh;

  // clients
  let ch='';
  if(!s.clients.length)ch='<p class="muted">No clients yet.</p>';
  s.clients.forEach(c=>{
    let pos='<p class="muted">empty portfolio</p>';
    if(c.positions.length){
      pos='<table><tr><th>Sym</th><th class="num">Qty</th><th class="num">Avg</th><th class="num">Mkt val</th>'+
          '<th class="num">Unreal P/L</th><th class="num">Real P/L</th></tr>'+
          c.positions.map(p=>`<tr><td class="sym">${p.symbol}</td><td class="num">${p.qty}</td>`+
          `<td class="num">${money(p.avg)}</td><td class="num">${money(p.mktValue)}</td>`+
          `<td class="num ${cls(p.unrealized)}">${money(p.unrealized)}</td>`+
          `<td class="num ${cls(p.realized)}">${money(p.realized)}</td></tr>`).join('')+'</table>';
    }
    ch+=`<div style="margin-bottom:12px"><b>#${c.id} ${c.name}</b> &middot; `+
        `cash <b>${money(c.cash)}</b> &middot; portfolio ${money(c.portfolioValue)} &middot; `+
        `total <b>${money(c.total)}</b>${pos}</div>`;
  });
  $('clients').innerHTML=ch;

  // trades
  let th='';
  if(!s.trades.length)th='<p class="muted">No trades yet.</p>';
  else th='<table><tr><th>#</th><th>Time</th><th>Sym</th><th class="num">Qty</th>'+
        '<th class="num">Price</th><th>Buyer</th><th>Seller</th></tr>'+
        s.trades.map(t=>`<tr><td>${t.id}</td><td class="muted">${t.time}</td><td class="sym">${t.symbol}</td>`+
        `<td class="num">${t.qty}</td><td class="num">${money(t.price)}</td>`+
        `<td>${t.buyer}</td><td>${t.seller}</td></tr>`).join('')+'</table>';
  $('trades').innerHTML=th;

  // report
  const r=s.report;
  $('report').innerHTML=`<table>`+
    `<tr><th>Number of trades</th><td class="num">${r.numTrades}</td></tr>`+
    `<tr><th>Trading volume</th><td class="num">${money(r.volume)} USD</td></tr>`+
    `<tr><th>Most traded symbol</th><td class="num sym">${r.mostTraded}</td></tr></table>`;
}

togglePrice();
api('/api/state');
</script>
</body></html>)PAGE";

// --------------------------------------------------------------------------
//  Minimal HTTP plumbing.
// --------------------------------------------------------------------------
static std::string makeResponse(const std::string& status, const std::string& type,
                                const std::string& body) {
    std::ostringstream os;
    os << "HTTP/1.1 " << status << "\r\n"
       << "Content-Type: " << type << "\r\n"
       << "Content-Length: " << body.size() << "\r\n"
       << "Connection: close\r\n\r\n"
       << body;
    return os.str();
}

static void sendAll(SOCKET sock, const std::string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
        int n = send(sock, data.data() + sent, (int)(data.size() - sent), 0);
        if (n <= 0) break;
        sent += n;
    }
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) { std::cerr << "socket() failed.\n"; WSACleanup(); return 1; }

    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    InetPtonA(AF_INET, "127.0.0.1", &addr.sin_addr);

    int activePort = 0;
    for (int candidate : PORT_CANDIDATES) {
        addr.sin_port = htons((u_short)candidate);
        if (bind(server, (sockaddr*)&addr, sizeof(addr)) != SOCKET_ERROR) {
            activePort = candidate;
            break;
        }
    }
    if (activePort == 0) {
        std::cerr << "bind() failed: all candidate ports are in use.\n";
        closesocket(server); WSACleanup(); return 1;
    }
    if (listen(server, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "listen() failed.\n";
        closesocket(server); WSACleanup(); return 1;
    }

    TradingPlatform platform;   // the shared core, lives for the whole session

    const std::string url = "http://localhost:" + std::to_string(activePort) + "/";
    std::cout << "Mini Trading Platform - web UI running at " << url << "\n"
              << "If your browser does not open automatically, open that URL manually.\n"
              << "(press Ctrl+C in this window to stop the server)" << std::endl;
    std::system(("start " + url).c_str());

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        // Read the request (headers + optional body).
        std::string req;
        char buf[4096];
        int n;
        size_t headerEnd = std::string::npos;
        while ((n = recv(client, buf, sizeof(buf), 0)) > 0) {
            req.append(buf, n);
            headerEnd = req.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                // Make sure we also have the full body if Content-Length is set.
                size_t clPos = req.find("Content-Length:");
                if (clPos != std::string::npos && clPos < headerEnd) {
                    int len = std::atoi(req.c_str() + clPos + 15);
                    size_t bodyHave = req.size() - (headerEnd + 4);
                    if ((int)bodyHave >= len) break;
                } else {
                    break;
                }
            }
        }
        if (req.empty()) { closesocket(client); continue; }

        // Parse request line.
        std::string method, path;
        {
            std::istringstream rl(req);
            rl >> method >> path;
        }

        std::string response;
        if (path == "/" || path == "/index.html") {
            response = makeResponse("200 OK", "text/html; charset=utf-8", INDEX_HTML);
        } else if (path.rfind("/api/", 0) == 0) {
            std::string body;
            if (headerEnd != std::string::npos) body = req.substr(headerEnd + 4);
            auto params = parseQuery(body);
            std::string json = handleApi(platform, path, params);
            response = makeResponse("200 OK", "application/json", json);
        } else {
            response = makeResponse("404 Not Found", "text/plain", "Not found");
        }

        sendAll(client, response);
        closesocket(client);
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
