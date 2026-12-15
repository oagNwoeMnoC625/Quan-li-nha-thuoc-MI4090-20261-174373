// include/domain/strategy/PricingStrategy.hpp
#pragma once
#include <vector>

namespace pharmacy {

class InvoiceItem; // Forward declaration

class PricingStrategy {
public:
    virtual ~PricingStrategy() = default;
    virtual double calculateTotal(const std::vector<InvoiceItem>& items) const = 0;
};

class StandardPricing : public PricingStrategy {
public:
    double calculateTotal(const std::vector<InvoiceItem>& items) const override;
};

class InsurancePricing : public PricingStrategy {
private:
    double coverageRate_;
public:
    explicit InsurancePricing(double coverageRate) : coverageRate_(coverageRate) {}
    double calculateTotal(const std::vector<InvoiceItem>& items) const override;
};

} // namespace pharmacy