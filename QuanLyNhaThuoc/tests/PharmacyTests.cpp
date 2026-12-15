#include "config/AppConfig.hpp"
#include "repository/CsvBatchRepository.hpp"
#include "service/SalesService.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace pharmacy;

template <typename Ex, typename Fn>
void assertThrows(Fn&& fn, const std::string& testName) {
    bool caught = false;
    try { fn(); } catch (const Ex&) { caught = true; }
    if (!caught) {
        std::cerr << "[FAIL] " << testName << " (không ném ngoại lệ kỳ vọng)\n";
        std::exit(1);
    }
}

int main() {
    AppConfig cfg;
    Date today{2026, 12, 16};
    auto supValid = std::make_shared<Supplier>("SUP-1", "DHG", "LIC-1", "0900", true);
    auto supInvalid = std::make_shared<Supplier>("SUP-2", "BadSup", "LIC-0", "0901", false);
    auto rxMed = std::make_shared<PrescriptionMedicine>("RX-1", "Augmentin", "Amox", 20000, 10);
    auto otcMed = std::make_shared<OTCMedicine>("OTC-1", "Panadol", "Para", 10000, 10, 5);
    auto pharmacist = std::make_shared<Pharmacist>("P1", "An", "CCHN-1");
    auto patient = std::make_shared<Patient>("BN1", "Bình", "0911", "BHYT-1");

    auto makeServices = [&]() {
        auto bRepo = std::make_shared<InMemoryBatchRepository>();
        auto iRepo = std::make_shared<InMemoryInvoiceRepository>();
        auto alertMgr = std::make_shared<ExpiryAlertManager>();
        alertMgr->subscribe(std::make_shared<AutoQuarantineObserver>());
        auto invSvc = std::make_shared<InventoryService>(bRepo, std::make_shared<FEFOStrategy>(), alertMgr, cfg);
        auto salesSvc = std::make_shared<SalesService>(invSvc, iRepo);
        return std::make_tuple(bRepo, iRepo, invSvc, salesSvc);
    };

    // TC01: Nhập lô hợp lệ (BR05)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L1", otcMed, supValid, Date{2027, 6, 1}, 50, 7000), today);
        assert(bRepo->findByBatchNumber("L1")->getQuantityAvailable() == 50);
    }

    // TC02: Chặn nhập lô hạn dùng dưới 60 ngày (BR05)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        assertThrows<PharmacyException>([&]() {
            invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-SHORT", otcMed, supValid, Date{2027, 1, 10}, 10, 7000), today);
        }, "TC02");
    }

    // TC03: Chặn nhập lô từ NCC không có giấy phép (BR05)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        assertThrows<PharmacyException>([&]() {
            invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-BAD", otcMed, supInvalid, Date{2027, 8, 1}, 10, 7000), today);
        }, "TC03");
    }

    // TC04: Thuốc OTC mua hợp lệ không cần đơn & chặn vượt giới hạn (BR02)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-OTC", otcMed, supValid, Date{2027, 8, 1}, 20, 7000), today);
        auto inv = salesSvc->createInvoice(pharmacist, nullptr, nullptr, {{otcMed, 3}}, std::make_shared<StandardPricing>(), today);
        assert(std::abs(inv.getTotalAmount() - 30000.0) < 1e-6);
        assertThrows<PharmacyException>([&]() {
            salesSvc->createInvoice(pharmacist, nullptr, nullptr, {{otcMed, 6}}, std::make_shared<StandardPricing>(), today);
        }, "TC04-Limit");
    }

    // TC05: Chặn bán thuốc kê đơn khi thiếu đơn (BR01)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-RX", rxMed, supValid, Date{2027, 8, 1}, 20, 15000), today);
        assertThrows<InvalidPrescriptionException>([&]() {
            salesSvc->createInvoice(pharmacist, patient, nullptr, {{rxMed, 2}}, std::make_shared<StandardPricing>(), today);
        }, "TC05");
    }

    // TC06: Chặn dùng lại đơn thuốc đã cấp phát (BR07)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-RX", rxMed, supValid, Date{2027, 8, 1}, 20, 15000), today);
        auto rx = std::make_shared<Prescription>("RX-10", patient, "BS-1", today, Date{2026, 12, 20}, std::unordered_set<std::string>{"RX-1"});
        salesSvc->createInvoice(pharmacist, patient, rx, {{rxMed, 2}}, std::make_shared<StandardPricing>(), today);
        assertThrows<InvalidPrescriptionException>([&]() {
            salesSvc->createInvoice(pharmacist, patient, rx, {{rxMed, 2}}, std::make_shared<StandardPricing>(), today);
        }, "TC06");
    }

    // TC07: Chiến lược FEFO tự động rút lô cận hạn trước rồi mới sang lô sau (BR04)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-LATE", rxMed, supValid, Date{2027, 10, 1}, 20, 15000), today);
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-EARLY", rxMed, supValid, Date{2027, 3, 1}, 10, 15000), today);
        auto rx = std::make_shared<Prescription>("RX-FEFO", patient, "BS-1", today, Date{2026, 12, 20}, std::unordered_set<std::string>{"RX-1"});
        auto inv = salesSvc->createInvoice(pharmacist, patient, rx, {{rxMed, 15}}, std::make_shared<StandardPricing>(), today);
        assert(bRepo->findByBatchNumber("L-EARLY")->getQuantityAvailable() == 0);
        assert(bRepo->findByBatchNumber("L-EARLY")->getStatus() == BatchStatus::DEPLETED);
        assert(bRepo->findByBatchNumber("L-LATE")->getQuantityAvailable() == 15);
        assert(inv.getItems().size() == 2);
    }

    // TC08: Observer tự động cách ly lô quá hạn khi quét kho (BR06)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        bRepo->save(std::make_shared<BatchLot>("L-OLD", otcMed, supValid, Date{2026, 12, 1}, 10, 7000));
        bRepo->save(std::make_shared<BatchLot>("L-NEAR", otcMed, supValid, Date{2026, 12, 25}, 10, 7000));
        int alerts = invSvc->scanExpiringBatches(today);
        assert(alerts == 2);
        assert(bRepo->findByBatchNumber("L-OLD")->getStatus() == BatchStatus::QUARANTINED);
        assert(bRepo->findByBatchNumber("L-NEAR")->getStatus() == BatchStatus::NEAR_EXPIRY);
    }

    // TC09: Chặn bán lô đang cách ly & truy xuất hóa đơn theo lô (BR03, BR08)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-Q", otcMed, supValid, Date{2027, 8, 1}, 10, 7000), today);
        salesSvc->createInvoice(pharmacist, nullptr, nullptr, {{otcMed, 2}}, std::make_shared<StandardPricing>(), today);
        invSvc->quarantineBatch("L-Q");
        assert(iRepo->findByBatchNumber("L-Q").size() == 1);
        assertThrows<InsufficientStockException>([&]() {
            salesSvc->createInvoice(pharmacist, nullptr, nullptr, {{otcMed, 1}}, std::make_shared<StandardPricing>(), today);
        }, "TC09");
    }

    // TC10: Chiến lược tính giá BHYT (PricingStrategy)
    {
        auto [bRepo, iRepo, invSvc, salesSvc] = makeServices();
        invSvc->receiveBatchLot(std::make_shared<BatchLot>("L-INS", otcMed, supValid, Date{2027, 8, 1}, 10, 7000), today);
        auto inv = salesSvc->createInvoice(pharmacist, patient, nullptr, {{otcMed, 5}}, std::make_shared<InsurancePricing>(0.80), today);
        assert(std::abs(inv.getTotalAmount() - 10000.0) < 1e-6); // 50,000 * (1 - 0.8) = 10,000
    }

    std::cout << "PASS: 10/10 Unit Tests thanh cong!\n";
    return 0;
}