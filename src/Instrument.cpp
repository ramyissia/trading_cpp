#include "Instrument.h"
#include <iomanip>

Instrument::Instrument(const std::string& symbol,
                       const std::string& companyName,
                       double marketPrice)
    : symbol(symbol), companyName(companyName), marketPrice(marketPrice) {}

const std::string& Instrument::getSymbol() const { return symbol; }
const std::string& Instrument::getCompanyName() const { return companyName; }
double Instrument::getMarketPrice() const { return marketPrice; }

void Instrument::setMarketPrice(double price) {
    if (price >= 0.0)
        marketPrice = price;
}

bool Instrument::operator==(const Instrument& other) const {
    return symbol == other.symbol;
}

bool Instrument::operator<(const Instrument& other) const {
    return symbol < other.symbol;
}

std::ostream& operator<<(std::ostream& os, const Instrument& inst) {
    os << std::left << std::setw(6) << inst.symbol
       << " | " << std::setw(22) << inst.companyName
       << " | " << std::fixed << std::setprecision(2)
       << inst.marketPrice << " USD";
    return os;
}
