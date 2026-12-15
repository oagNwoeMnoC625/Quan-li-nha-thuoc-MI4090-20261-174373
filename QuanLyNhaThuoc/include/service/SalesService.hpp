// include/service/SalesService.hpp
#pragma once
#include "service/InventoryService.hpp"
#include <utility>
#include <vector>

namespace pharmacy {

class SalesService {
private:
    std::shared_ptr<InventoryService> inventoryService_;
    std::shared_ptr<InvoiceRepository> invoiceRepo_;
    int invoiceCounter_ = 0;

public:
    SalesService(std::shared_ptr<InventoryService> invService, std::shared_ptr<InvoiceRepository> invRepo);

    SalesInvoice createInvoice(const std::shared_ptr<Pharmacist>& pharmacist,
                               const std::shared_ptr<Patient>& patient,
                               const std::shared_ptr<Prescription>& rx,
                               const std::vector<std::pair<std::shared_ptr<Medicine>, int>>& cart,
                               const std::shared_ptr<PricingStrategy>& pricing,
                               const Date& today);
};

} // namespace pharmacy