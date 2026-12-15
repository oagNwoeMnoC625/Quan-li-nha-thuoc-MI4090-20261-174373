// src/service/InventoryService.cpp
#include "service/InventoryService.hpp"

namespace pharmacy {

InventoryService::InventoryService(std::shared_ptr<BatchRepository> repo,
                                   std::shared_ptr<StockAllocationStrategy> strategy,
                                   std::shared_ptr<ExpiryAlertManager> alertMgr,
                                   AppConfig config)
    : batchRepo_(std::move(repo)), allocationStrategy_(std::move(strategy)),
      alertManager_(std::move(alertMgr)), config_(std::move(config)) {}

void InventoryService::receiveBatchLot(std::shared_ptr<BatchLot> lot, const Date& today) {
    if (!lot->getSupplier()->isLicenseActive()) {
        throw PharmacyException("Nhà cung cấp " + lot->getSupplier()->getName() + " không có giấy phép hợp lệ.");
    }
    long long shelfLife = Date::daysBetween(today, lot->getExpiryDate());
    if (shelfLife < config_.getMinImportShelfLifeDays()) {
        throw PharmacyException("Hạn dùng lô nhập phải tối thiểu " +
                                std::to_string(config_.getMinImportShelfLifeDays()) + " ngày.");
    }
    batchRepo_->save(std::move(lot));
}

AllocationPlan InventoryService::allocateAndDeduct(const std::shared_ptr<Medicine>& med, int qty, const Date& today) {
    auto lots = batchRepo_->findByMedicineId(med->getMedicineId());
    auto plan = allocationStrategy_->allocate(lots, qty, today);
    for (auto& [lot, takeQty] : plan) {
        lot->deductStock(takeQty, today);
        batchRepo_->save(lot);
    }
    return plan;
}

int InventoryService::scanExpiringBatches(const Date& today) {
    int alertCount = 0;
    int warnDays = config_.getExpiryWarningDays();
    for (const auto& lot : batchRepo_->findAll()) {
        auto alertOpt = lot->evaluateExpiry(today, warnDays);
        if (alertOpt.has_value()) {
            long long daysLeft = Date::daysBetween(today, lot->getExpiryDate());
            alertManager_->notifyAll(ExpiryAlertEvent{lot, *alertOpt, daysLeft});
            batchRepo_->save(lot);
            ++alertCount;
        }
    }
    return alertCount;
}

void InventoryService::quarantineBatch(const std::string& batchNumber) {
    auto lot = batchRepo_->findByBatchNumber(batchNumber);
    if (!lot) throw PharmacyException("Không tìm thấy lô: " + batchNumber);
    lot->quarantine();
    batchRepo_->save(lot);
}

} // namespace pharmacy