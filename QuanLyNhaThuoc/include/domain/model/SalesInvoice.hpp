#pragma once
#include "domain/model/Actors.hpp"
#include "domain/model/BatchLot.hpp"
#include "domain/model/Prescription.hpp"
#include "domain/strategy/PricingStrategy.hpp"
#include "exception/PharmacyExceptions.hpp"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace pharmacy {

class InvoiceItem {
private:
    std::shared_ptr<BatchLot> batchLot_;
    int quantity_;
    double unitPrice_;

public:
    InvoiceItem(std::shared_ptr<BatchLot> lot, int qty)
        : batchLot_(std::move(lot)), quantity_(qty) {
        if (!batchLot_ || quantity_ <= 0) {
            throw std::invalid_argument("Lô thuốc không hợp lệ hoặc số lượng <= 0.");
        }
        unitPrice_ = batchLot_->getMedicine()->getUnitPrice();
    }

    double getSubTotal() const { return unitPrice_ * quantity_; }
    std::shared_ptr<BatchLot> getBatchLot() const { return batchLot_; }
    int getQuantity() const { return quantity_; }
    double getUnitPrice() const { return unitPrice_; }
};

class SalesInvoice {
private:
    std::string invoiceId_;
    std::shared_ptr<Pharmacist> pharmacist_;
    std::shared_ptr<Patient> patient_;
    std::shared_ptr<Prescription> prescription_;
    std::vector<InvoiceItem> items_;
    double totalAmount_;

    SalesInvoice(std::string id, std::shared_ptr<Pharmacist> p, std::shared_ptr<Patient> pat,
                 std::shared_ptr<Prescription> rx, std::vector<InvoiceItem> items, double total)
        : invoiceId_(std::move(id)), pharmacist_(std::move(p)), patient_(std::move(pat)),
          prescription_(std::move(rx)), items_(std::move(items)), totalAmount_(total) {}

public:
    const std::string& getInvoiceId() const { return invoiceId_; }
    const std::vector<InvoiceItem>& getItems() const { return items_; }
    double getTotalAmount() const { return totalAmount_; }

    bool containsBatch(const std::string& batchNumber) const {
        return std::any_of(items_.begin(), items_.end(), [&](const InvoiceItem& item) {
            return item.getBatchLot()->getBatchNumber() == batchNumber;
        });
    }

    class Builder {
    private:
        std::string invoiceId_;
        std::shared_ptr<Pharmacist> pharmacist_;
        std::shared_ptr<Patient> patient_;
        std::shared_ptr<Prescription> prescription_;
        std::shared_ptr<PricingStrategy> pricing_ = std::make_shared<StandardPricing>();
        std::vector<InvoiceItem> items_;

    public:
        Builder(std::string id, std::shared_ptr<Pharmacist> p)
            : invoiceId_(std::move(id)), pharmacist_(std::move(p)) {}

        Builder& withPatient(std::shared_ptr<Patient> pat) { patient_ = std::move(pat); return *this; }
        Builder& withPrescription(std::shared_ptr<Prescription> rx) {
            prescription_ = std::move(rx);
            if (prescription_ && !patient_) patient_ = prescription_->getPatient();
            return *this;
        }
        Builder& withPricingStrategy(std::shared_ptr<PricingStrategy> strategy) {
            if (strategy) pricing_ = std::move(strategy);
            return *this;
        }
        Builder& addItem(std::shared_ptr<BatchLot> lot, int qty) {
            items_.emplace_back(std::move(lot), qty);
            return *this;
        }

        SalesInvoice build() {
            if (items_.empty()) throw PharmacyException("Hóa đơn phải có ít nhất một dòng hàng.");
            if (prescription_) prescription_->markAsDispensed(); // BR07
            double total = pricing_->calculateTotal(items_);
            return SalesInvoice(invoiceId_, pharmacist_, patient_, prescription_, std::move(items_), total);
        }
    };
};

} // namespace pharmacy