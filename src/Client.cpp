#include "Client.h"
#include "Exceptions.h"
#include <iomanip>

Client::Client(int id, const std::string& name, double cash)
    : id(id), name(name), cash(cash < 0.0 ? 0.0 : cash) {}

int Client::getId() const { return id; }
const std::string& Client::getName() const { return name; }
double Client::getCash() const { return cash; }

Portfolio& Client::getPortfolio() { return portfolio; }
const Portfolio& Client::getPortfolio() const { return portfolio; }

void Client::deposit(double amount) {
    if (amount <= 0.0)
        throw InvalidOrderException("deposit amount must be positive");
    cash += amount;
}

void Client::debit(double amount) {
    if (amount < 0.0)
        throw InvalidOrderException("debit amount must be positive");
    if (amount > cash)
        throw InsufficientFundsException(
            name + " needs " + std::to_string(amount) +
            " but only has " + std::to_string(cash));
    cash -= amount;   // guaranteed to stay >= 0
}

void Client::credit(double amount) {
    if (amount > 0.0)
        cash += amount;
}

double Client::portfolioValue() const {
    return portfolio.totalMarketValue();
}

double Client::totalAccountValue() const {
    return cash + portfolioValue();
}

bool Client::operator==(const Client& other) const {
    return id == other.id;
}

std::ostream& operator<<(std::ostream& os, const Client& c) {
    os << std::fixed << std::setprecision(2);
    os << "Client #" << c.id << " - " << c.name << "\n"
       << "  Cash balance    : " << c.cash << " USD\n"
       << "  Portfolio value : " << c.portfolioValue() << " USD\n"
       << "  Total account   : " << c.totalAccountValue() << " USD\n"
       << "  Positions:\n" << c.portfolio;
    return os;
}
