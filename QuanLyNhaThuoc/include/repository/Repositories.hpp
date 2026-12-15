// include/repository/Repositories.hpp
#pragma once
#include "domain/model/BatchLot.hpp"
#include "domain/model/SalesInvoice.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace pharmacy {

class BatchRepository {
public:
    virtual ~BatchRepository() = default;
    virtual void save(std::shared_ptr<BatchLot> lot) = 0;
    virtual std::shared_ptr<BatchLot> findByBatchNumber(const std::string& batchNo) const = 0;
    virtual std::vector<std::shared_ptr<BatchLot>> findByMedicineId(const std::string& medId) const = 0;
    virtual std::vector<std::shared_ptr<BatchLot>> findAll() const = 0;
};

class InvoiceRepository {
public:
    virtual ~InvoiceRepository() = default;
    virtual void save(const SalesInvoice& invoice) = 0;
    virtual std::vector<SalesInvoice> findByBatchNumber(const std::string& batchNo) const = 0;
};

} // namespace pharmacy