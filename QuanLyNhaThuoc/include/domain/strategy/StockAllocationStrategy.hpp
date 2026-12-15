// include/domain/strategy/StockAllocationStrategy.hpp
#pragma once
#include "domain/model/BatchLot.hpp"
#include "exception/PharmacyExceptions.hpp"
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace pharmacy {

using AllocationPlan = std::vector<std::pair<std::shared_ptr<BatchLot>, int>>;

class StockAllocationStrategy {
public:
    virtual ~StockAllocationStrategy() = default;
    virtual AllocationPlan allocate(const std::vector<std::shared_ptr<BatchLot>>& lots,
                                    int requestedQty, const Date& today) const = 0;
};

class FEFOStrategy : public StockAllocationStrategy {
public:
    AllocationPlan allocate(const std::vector<std::shared_ptr<BatchLot>>& lots,
                            int requestedQty, const Date& today) const override {
        std::vector<std::shared_ptr<BatchLot>> sellable;
        for (const auto& lot : lots) {
            if (lot->isSellable(today)) sellable.push_back(lot);
        }
        std::sort(sellable.begin(), sellable.end(), [](const auto& a, const auto& b) {
            return a->getExpiryDate() < b->getExpiryDate();
        });

        AllocationPlan plan;
        int remaining = requestedQty;
        for (const auto& lot : sellable) {
            if (remaining == 0) break;
            int take = std::min(lot->getQuantityAvailable(), remaining);
            plan.emplace_back(lot, take);
            remaining -= take;
        }
        if (remaining > 0) {
            throw InsufficientStockException("Không đủ tồn kho khả dụng (thiếu " + std::to_string(remaining) + ").");
        }
        return plan;
    }
};

} // namespace pharmacy