// include/repository/CsvBatchRepository.hpp
#pragma once
#include "repository/Repositories.hpp"
#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace pharmacy {

class InMemoryBatchRepository : public BatchRepository {
protected:
    std::unordered_map<std::string, std::shared_ptr<BatchLot>> storage_;

public:
    void save(std::shared_ptr<BatchLot> lot) override {
        storage_[lot->getBatchNumber()] = std::move(lot);
    }

    std::shared_ptr<BatchLot> findByBatchNumber(const std::string& batchNo) const override {
        auto it = storage_.find(batchNo);
        return it != storage_.end() ? it->second : nullptr;
    }

    std::vector<std::shared_ptr<BatchLot>> findByMedicineId(const std::string& medId) const override {
        std::vector<std::shared_ptr<BatchLot>> result;
        for (const auto& [key, lot] : storage_) {
            if (lot->getMedicine()->getMedicineId() == medId) result.push_back(lot);
        }
        return result;
    }

    std::vector<std::shared_ptr<BatchLot>> findAll() const override {
        std::vector<std::shared_ptr<BatchLot>> result;
        for (const auto& [key, lot] : storage_) result.push_back(lot);
        return result;
    }
};

class InMemoryInvoiceRepository : public InvoiceRepository {
private:
    std::vector<SalesInvoice> invoices_;

public:
    void save(const SalesInvoice& invoice) override { invoices_.push_back(invoice); }

    std::vector<SalesInvoice> findByBatchNumber(const std::string& batchNo) const override {
        std::vector<SalesInvoice> matched;
        for (const auto& inv : invoices_) {
            if (inv.containsBatch(batchNo)) matched.push_back(inv);
        }
        return matched;
    }
};

} // namespace pharmacy