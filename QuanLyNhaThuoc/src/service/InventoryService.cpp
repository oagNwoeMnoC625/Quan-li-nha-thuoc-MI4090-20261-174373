// include/service/InventoryService.hpp
#pragma once
#include "config/AppConfig.hpp"
#include "domain/observer/ExpiryObserver.hpp"
#include "domain/strategy/StockAllocationStrategy.hpp"
#include "repository/Repositories.hpp"
#include <memory>

namespace pharmacy {

class InventoryService {
private:
    std::shared_ptr<BatchRepository> batchRepo_;
    std::shared_ptr<StockAllocationStrategy> allocationStrategy_;
    std::shared_ptr<ExpiryAlertManager> alertManager_;
    AppConfig config_;

public:
    InventoryService(std::shared_ptr<BatchRepository> repo,
                     std::shared_ptr<StockAllocationStrategy> strategy,
                     std::shared_ptr<ExpiryAlertManager> alertMgr,
                     AppConfig config);

    void receiveBatchLot(std::shared_ptr<BatchLot> lot, const Date& today);
    AllocationPlan allocateAndDeduct(const std::shared_ptr<Medicine>& med, int qty, const Date& today);
    int scanExpiringBatches(const Date& today);
    void quarantineBatch(const std::string& batchNumber);
};

} // namespace pharmacy