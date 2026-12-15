#pragma once
#include "domain/model/Date.hpp"
#include "domain/model/Medicine.hpp"
#include "domain/model/Supplier.hpp"
#include "exception/PharmacyExceptions.hpp"
#include <memory>
#include <optional>
#include <string>

namespace pharmacy {

enum class BatchStatus { AVAILABLE, NEAR_EXPIRY, EXPIRED, QUARANTINED, DEPLETED };
enum class AlertType { NEAR_EXPIRY, EXPIRED };

inline std::string toString(BatchStatus s) {
    switch (s) {
        case BatchStatus::AVAILABLE: return "AVAILABLE";
        case BatchStatus::NEAR_EXPIRY: return "NEAR_EXPIRY";
        case BatchStatus::EXPIRED: return "EXPIRED";
        case BatchStatus::QUARANTINED: return "QUARANTINED";
        case BatchStatus::DEPLETED: return "DEPLETED";
    }
    return "UNKNOWN";
}

class BatchLot {
private:
    std::string batchNumber_;
    std::shared_ptr<Medicine> medicine_;
    std::shared_ptr<Supplier> supplier_;
    Date expiryDate_;
    int quantityAvailable_;
    double importPrice_;
    BatchStatus status_;

public:
    BatchLot(std::string batchNumber, std::shared_ptr<Medicine> med, std::shared_ptr<Supplier> sup,
             Date expiryDate, int quantity, double importPrice, BatchStatus status = BatchStatus::AVAILABLE)
        : batchNumber_(std::move(batchNumber)), medicine_(std::move(med)), supplier_(std::move(sup)),
          expiryDate_(expiryDate), quantityAvailable_(quantity), importPrice_(importPrice), status_(status) {
        if (batchNumber_.empty() || !medicine_ || !supplier_) {
            throw std::invalid_argument("Thông tin lô thuốc không hợp lệ.");
        }
        if (quantityAvailable_ < 0 || importPrice_ < 0) {
            throw std::invalid_argument("Số lượng và giá nhập không được âm.");
        }
    }

    bool isSellable(const Date& today) const {
        return (status_ == BatchStatus::AVAILABLE || status_ == BatchStatus::NEAR_EXPIRY) &&
               quantityAvailable_ > 0 && (today < expiryDate_);
    }

    void deductStock(int qty, const Date& today) {
        if (!isSellable(today)) {
            throw PharmacyException("Lô " + batchNumber_ + " ở trạng thái " + toString(status_) + ", không thể bán.");
        }
        if (qty <= 0 || qty > quantityAvailable_) {
            throw InsufficientStockException("Số lượng xuất vượt tồn khả dụng của lô " + batchNumber_);
        }
        quantityAvailable_ -= qty;
        if (quantityAvailable_ == 0) status_ = BatchStatus::DEPLETED;
    }

    std::optional<AlertType> evaluateExpiry(const Date& today, int warningDays) {
        if (quantityAvailable_ <= 0 || status_ == BatchStatus::QUARANTINED) return std::nullopt;
        long long daysLeft = Date::daysBetween(today, expiryDate_);
        if (daysLeft <= 0) {
            status_ = BatchStatus::EXPIRED;
            return AlertType::EXPIRED;
        }
        if (daysLeft <= warningDays) {
            status_ = BatchStatus::NEAR_EXPIRY;
            return AlertType::NEAR_EXPIRY;
        }
        return std::nullopt;
    }

    void quarantine() { status_ = BatchStatus::QUARANTINED; }

    const std::string& getBatchNumber() const { return batchNumber_; }
    std::shared_ptr<Medicine> getMedicine() const { return medicine_; }
    std::shared_ptr<Supplier> getSupplier() const { return supplier_; }
    Date getExpiryDate() const { return expiryDate_; }
    int getQuantityAvailable() const { return quantityAvailable_; }
    double getImportPrice() const { return importPrice_; }
    BatchStatus getStatus() const { return status_; }
};

} // namespace pharmacy