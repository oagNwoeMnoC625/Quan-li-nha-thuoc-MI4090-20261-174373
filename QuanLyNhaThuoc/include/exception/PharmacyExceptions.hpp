#pragma once
#include <stdexcept>
#include <string>

namespace pharmacy {

class PharmacyException : public std::runtime_error {
public:
    explicit PharmacyException(const std::string& msg) : std::runtime_error(msg) {}
};

class InvalidPrescriptionException : public PharmacyException {
public:
    explicit InvalidPrescriptionException(const std::string& msg) : PharmacyException(msg) {}
};

class InsufficientStockException : public PharmacyException {
public:
    explicit InsufficientStockException(const std::string& msg) : PharmacyException(msg) {}
};

class DataStorageException : public PharmacyException {
public:
    explicit DataStorageException(const std::string& msg) : PharmacyException(msg) {}
};

} // namespace pharmacy