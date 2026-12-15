#pragma once
#include "config/AppConfig.hpp"
#include "domain/model/Actors.hpp"
#include "domain/model/BatchLot.hpp"
#include "domain/model/Medicine.hpp"
#include "domain/model/Prescription.hpp"
#include "domain/model/SalesInvoice.hpp"
#include "domain/model/Supplier.hpp"
#include "domain/strategy/PricingStrategy.hpp"
#include "exception/PharmacyExceptions.hpp"
#include "repository/Repositories.hpp"
#include "service/InventoryService.hpp"
#include "service/SalesService.hpp"

#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace pharmacy {

struct ActionResult {
    bool success;
    std::string message;
};

class PharmacyController {
private:
    std::shared_ptr<InventoryService> inventoryService_;
    std::shared_ptr<SalesService> salesService_;
    std::shared_ptr<BatchRepository> batchRepo_;
    std::shared_ptr<InvoiceRepository> invoiceRepo_;
    AppConfig config_;

    // Danh mục tham chiếu đang hoạt động trong phiên làm việc
    std::unordered_map<std::string, std::shared_ptr<Medicine>> medicines_;
    std::unordered_map<std::string, std::shared_ptr<Supplier>> suppliers_;
    std::unordered_map<std::string, std::shared_ptr<Patient>> patients_;
    std::unordered_map<std::string, std::shared_ptr<Prescription>> prescriptions_;
    std::shared_ptr<Pharmacist> activePharmacist_;

public:
    PharmacyController(std::shared_ptr<InventoryService> invSvc,
                       std::shared_ptr<SalesService> salesSvc,
                       std::shared_ptr<BatchRepository> batchRepo,
                       std::shared_ptr<InvoiceRepository> invoiceRepo,
                       AppConfig config,
                       std::shared_ptr<Pharmacist> activePharmacist)
        : inventoryService_(std::move(invSvc)),
          salesService_(std::move(salesSvc)),
          batchRepo_(std::move(batchRepo)),
          invoiceRepo_(std::move(invoiceRepo)),
          config_(std::move(config)),
          activePharmacist_(std::move(activePharmacist)) {}

    // Đăng ký dữ liệu danh mục ban đầu từ Main
    void registerMedicine(const std::shared_ptr<Medicine>& med) {
        medicines_[med->getMedicineId()] = med;
    }
    void registerSupplier(const std::shared_ptr<Supplier>& sup) {
        suppliers_[sup->getSupplierId()] = sup;
    }
    void registerPatient(const std::shared_ptr<Patient>& pat) {
        patients_[pat->getPatientId()] = pat;
    }

    // Các hàm truy vấn phục vụ hiển thị cho ConsoleUI
    std::vector<std::shared_ptr<Medicine>> getAllMedicines() const {
        std::vector<std::shared_ptr<Medicine>> list;
        for (const auto& [id, med] : medicines_) list.push_back(med);
        return list;
    }

    std::vector<std::shared_ptr<BatchLot>> getAllBatches() const {
        return batchRepo_->findAll();
    }

    std::shared_ptr<Pharmacist> getActivePharmacist() const { return activePharmacist_; }

    // UC01: Nhập lô thuốc mới từ Nhà cung cấp
    ActionResult handleReceiveBatch(const std::string& batchNo,
                                    const std::string& medId,
                                    const std::string& supId,
                                    const std::string& expiryIso,
                                    int quantity,
                                    double importPrice,
                                    const Date& today) {
        try {
            auto medIt = medicines_.find(medId);
            if (medIt == medicines_.end()) {
                return {false, "[LOI DU LIEU] Khong tim thay ma thuoc: " + medId};
            }
            auto supIt = suppliers_.find(supId);
            if (supIt == suppliers_.end()) {
                return {false, "[LOI DU LIEU] Khong tim thay nha cung cap: " + supId};
            }

            Date expDate = Date::parse(expiryIso);
            auto lot = std::make_shared<BatchLot>(
                batchNo, medIt->second, supIt->second, expDate, quantity, importPrice);
            inventoryService_->receiveBatchLot(lot, today);

            return {true, "Nhap lo thanh cong: " + batchNo + " (" + medIt->second->getName() +
                          ", SL: " + std::to_string(quantity) + ", HSD: " + expDate.toString() + ")"};
        } catch (const PharmacyException& ex) {
            return {false, std::string("[VI PHAM NGHIỆP VỤ] ") + ex.what()};
        } catch (const std::exception& ex) {
            return {false, std::string("[LOI NHAP LIEU] ") + ex.what()};
        }
    }

    // UC02: Đăng ký đơn thuốc bác sĩ
    ActionResult handleRegisterPrescription(const std::string& rxId,
                                            const std::string& patientId,
                                            const std::string& doctorLicense,
                                            const Date& issuedDate,
                                            const std::string& validUntilIso,
                                            const std::unordered_set<std::string>& medIds) {
        try {
            auto patIt = patients_.find(patientId);
            if (patIt == patients_.end()) {
                return {false, "[LOI DU LIEU] Khong tim thay benh nhan: " + patientId};
            }
            Date validUntil = Date::parse(validUntilIso);
            auto rx = std::make_shared<Prescription>(
                rxId, patIt->second, doctorLicense, issuedDate, validUntil, medIds);
            prescriptions_[rxId] = rx;
            return {true, "Da ghi nhan don thuoc " + rxId + " cho benh nhan " + patIt->second->getFullName()};
        } catch (const std::exception& ex) {
            return {false, std::string("[LOI DON THUOC] ") + ex.what()};
        }
    }

    // UC03: Bán thuốc & Lập hóa đơn (FEFO + BHYT)
    ActionResult handleCreateInvoice(const std::string& patientId,
                                     const std::string& rxId,
                                     const std::vector<std::pair<std::string, int>>& cartIds,
                                     bool applyInsurance,
                                     const Date& today) {
        try {
            if (cartIds.empty()) {
                return {false, "[LOI] Gio hang dang trong."};
            }

            std::shared_ptr<Patient> patient = nullptr;
            if (!patientId.empty()) {
                auto it = patients_.find(patientId);
                if (it == patients_.end()) return {false, "[LOI] Khong tim thay benh nhan: " + patientId};
                patient = it->second;
            }

            std::shared_ptr<Prescription> rx = nullptr;
            if (!rxId.empty()) {
                auto it = prescriptions_.find(rxId);
                if (it == prescriptions_.end()) return {false, "[LOI] Khong tim thay don thuoc: " + rxId};
                rx = it->second;
            }

            std::vector<std::pair<std::shared_ptr<Medicine>, int>> cart;
            for (const auto& [medId, qty] : cartIds) {
                auto it = medicines_.find(medId);
                if (it == medicines_.end()) return {false, "[LOI] Khong tim thay thuoc: " + medId};
                cart.emplace_back(it->second, qty);
            }

            std::shared_ptr<PricingStrategy> pricing;
            if (applyInsurance) {
                if (!patient || !patient->hasValidInsurance()) {
                    return {false, "[VI PHAM] Benh nhan khong co the BHYT hop le de ap dung giam gia."};
                }
                pricing = std::make_shared<InsurancePricing>(config_.getInsuranceCoverage());
            } else {
                pricing = std::make_shared<StandardPricing>();
            }

            SalesInvoice invoice = salesService_->createInvoice(
                activePharmacist_, patient, rx, cart, pricing, today);

            std::ostringstream oss;
            oss << "Xuat hoa don " << invoice.getInvoiceId() << " thanh cong!\n"
                << "Duoc si: " << activePharmacist_->getDisplaySignature() << "\n"
                << "Chi tiet xuat kho theo FEFO:\n";
            for (const auto& item : invoice.getItems()) {
                oss << "  - " << item.getBatchLot()->getMedicine()->getName()
                    << " | Lo: " << item.getBatchLot()->getBatchNumber()
                    << " | HSD: " << item.getBatchLot()->getExpiryDate().toString()
                    << " | SL: " << item.getQuantity()
                    << " | Thanh tien: " << std::fixed << std::setprecision(0) << item.getSubTotal() << " VND\n";
            }
            oss << "=> TONG THANH TOAN: " << std::fixed << std::setprecision(0)
                << invoice.getTotalAmount() << " VND";
            return {true, oss.str()};
        } catch (const InvalidPrescriptionException& ex) {
            return {false, std::string("[LOI DON THUOC - BR01/BR07] ") + ex.what()};
        } catch (const InsufficientStockException& ex) {
            return {false, std::string("[LOI TON KHO - BR03/BR04] ") + ex.what()};
        } catch (const PharmacyException& ex) {
            return {false, std::string("[LOI NGHIEP VU] ") + ex.what()};
        } catch (const std::exception& ex) {
            return {false, std::string("[LOI HE THONG] ") + ex.what()};
        }
    }

    // UC04: Quét hạn sử dụng & kích hoạt chuỗi Observer
    ActionResult handleExpiryScan(const Date& today) {
        try {
            int count = inventoryService_->scanExpiringBatches(today);
            return {true, "Hoan tat quet kho. Phat hien " + std::to_string(count) + " lo can chu y / da cach ly."};
        } catch (const std::exception& ex) {
            return {false, std::string("[LOI QUET KHO] ") + ex.what()};
        }
    }

    // UC05: Cách ly lô thuốc lỗi & Truy xuất hóa đơn đã bán
    ActionResult handleQuarantineAndTrace(const std::string& batchNo) {
        try {
            inventoryService_->quarantineBatch(batchNo);
            auto affectedInvoices = invoiceRepo_->findByBatchNumber(batchNo);

            std::ostringstream oss;
            oss << "Da khoa va cach ly lo ["