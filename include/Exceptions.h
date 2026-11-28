// Exceptions.h - Unit IV: custom exception hierarchy derived from std::exception
#ifndef RELIEF_EXCEPTIONS_H
#define RELIEF_EXCEPTIONS_H

#include <exception>
#include <string>

namespace ReliefOps {

class ReliefException : public std::exception {
public:
    explicit ReliefException(const std::string& message) : message_(message) {}
    const char* what() const noexcept override { return message_.c_str(); }

private:
    std::string message_;
};

class CargoOverweightException : public ReliefException {
public:
    explicit CargoOverweightException(const std::string& m)
        : ReliefException("CARGO OVERWEIGHT: " + m) {}
};

class FuelDepletionException : public ReliefException {
public:
    explicit FuelDepletionException(const std::string& m)
        : ReliefException("FUEL DEPLETION: " + m) {}
};

class DamagedCorridorException : public ReliefException {
public:
    explicit DamagedCorridorException(const std::string& m)
        : ReliefException("DAMAGED CORRIDOR: " + m) {}
};

class InsufficientStockException : public ReliefException {
public:
    explicit InsufficientStockException(const std::string& m)
        : ReliefException("INSUFFICIENT STOCK: " + m) {}
};

class PersistenceException : public ReliefException {
public:
    explicit PersistenceException(const std::string& m)
        : ReliefException("FILE ERROR: " + m) {}
};

}  // namespace ReliefOps

#endif
