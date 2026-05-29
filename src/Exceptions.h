#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

// ---------------------------------------------------------------------------
//  Custom exception hierarchy for the trading platform.
//  All exceptions derive from std::runtime_error so they can be caught either
//  individually or through a single std::exception& reference.
// ---------------------------------------------------------------------------

class TradingException : public std::runtime_error {
public:
    explicit TradingException(const std::string& msg) : std::runtime_error(msg) {}
};

// Thrown when a client does not have enough cash to cover a buy order.
class InsufficientFundsException : public TradingException {
public:
    explicit InsufficientFundsException(const std::string& msg)
        : TradingException("Insufficient funds: " + msg) {}
};

// Thrown when a client tries to sell more shares than he owns.
class InsufficientSharesException : public TradingException {
public:
    explicit InsufficientSharesException(const std::string& msg)
        : TradingException("Insufficient shares: " + msg) {}
};

// Thrown when an order is malformed (negative quantity, bad price, ...).
class InvalidOrderException : public TradingException {
public:
    explicit InvalidOrderException(const std::string& msg)
        : TradingException("Invalid order: " + msg) {}
};

// Thrown when a client id cannot be resolved.
class ClientNotFoundException : public TradingException {
public:
    explicit ClientNotFoundException(const std::string& msg)
        : TradingException("Client not found: " + msg) {}
};

// Thrown when an instrument symbol cannot be resolved.
class InstrumentNotFoundException : public TradingException {
public:
    explicit InstrumentNotFoundException(const std::string& msg)
        : TradingException("Instrument not found: " + msg) {}
};

#endif // EXCEPTIONS_H
