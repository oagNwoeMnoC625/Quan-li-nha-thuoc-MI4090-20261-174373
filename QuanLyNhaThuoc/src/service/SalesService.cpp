// src/service/SalesService.cpp
#include "service/SalesService.hpp"
#include "domain/model/SalesInvoice.hpp"

namespace pharmacy {

double StandardPricing::calculateTotal(const std::vector<InvoiceItem>& items) const {
    double sum = 0.0;
    for (const auto& item : items) sum += item.getSubTotal();
    return sum;
}

double InsurancePricing::calculateTotal(const std::vector<InvoiceItem>& items) const {
    double sum = 0.0;
    for (const auto& item : items) sum += item.getSubTotal();
    return sum * (1.0 - coverageRate_);
}

SalesService::SalesService(std::shared_ptr<InventoryService> invService,
                           std::shared_ptr<InvoiceRepository> invRepo)
    : inventoryService_(std::move(invService)), invoiceRepo_(std::move(invRepo)) {}

SalesInvoice SalesService::createInvoice(const std::shared_ptr<Pharmacist>& pharmacist,
                                         const std::shared_ptr<Patient>& patient,
                                         const std::shared_ptr<Prescription>& rx,
                                         const std::vector<std::pair<std::shared_ptr<Medicine>, int>>& cart,
                                         const std::shared_ptr<PricingStrategy>& pricing,
                                         const Date& today) {
    // 1. Xác thực toàn bộ giỏ hàng trước khi trừ kho (đảm bảo tính nguyên tử)
    for (const auto& [med, qty] : cart) {
        med->validateSale(rx, qty, today);
    }

    // 2. Phân bổ FEFO và xây dựng hóa đơn qua Builder
    std::string invId = "INV-" + std::to_string(++invoiceCounter_);
    SalesInvoice::Builder builder(invId, pharmacist);
    builder.withPatient(patient).withPrescription(rx).withPricingStrategy(pricing);

    for (const auto& [med, qty] : cart) {
        auto plan = inventoryService_->allocateAndDeduct(med, qty, today);
        for (const auto& [lot, takeQty] : plan) {
            builder.addItem(lot, takeQty);
        }
    }

    SalesInvoice invoice = builder.build();
    invoiceRepo_->save(invoice);
    return invoice;
}

} // namespace pharmacy