#include "config/AppConfig.hpp"
#include "repository/CsvBatchRepository.hpp"
#include "service/SalesService.hpp"
#include "ui/ConsoleUI.hpp"
#include "ui/PharmacyController.hpp"
#include <iostream>

using namespace pharmacy;

int main() {
    try {
        AppConfig config("config/app.conf");
        auto batchRepo = std::make_shared<InMemoryBatchRepository>();
        auto invoiceRepo = std::make_shared<InMemoryInvoiceRepository>();
        auto alertMgr = std::make_shared<ExpiryAlertManager>();

        alertMgr->subscribe(std::make_shared<ConsoleAlertObserver>());
        alertMgr->subscribe(std::make_shared<AutoQuarantineObserver>());

        auto invService = std::make_shared<InventoryService>(
            batchRepo, std::make_shared<FEFOStrategy>(), alertMgr, config);
        auto salesService = std::make_shared<SalesService>(invService, invoiceRepo);

        auto pharmacist = std::make_shared<Pharmacist>("DS-01", "Nguyen Van An", "CCHN-9981");
        auto controller = std::make_shared<PharmacyController>(
            invService, salesService, batchRepo, invoiceRepo, config, pharmacist);

        // Nạp dữ liệu mẫu ban đầu để demo ngay trên giao diện Console
        Date today{2026, 12, 16};
        auto sup1 = std::make_shared<Supplier>("SUP-01", "Duoc Hau Giang", "GDP-2026", "0292-3891433", true);
        auto rxMed = std::make_shared<PrescriptionMedicine>("MED-RX01", "Augmentin 625mg", "Amoxicillin", 25000, 10);
        auto otcMed = std::make_shared<OTCMedicine>("MED-OTC01", "Panadol Extra", "Paracetamol", 15000, 20, 10);
        auto pat1 = std::make_shared<Patient>("BN-01", "Tran Thi Binh", "0901234567", "BHYT-HN01");

        controller->registerSupplier(sup1);
        controller->registerMedicine(rxMed);
        controller->registerMedicine(otcMed);
        controller->registerPatient(pat1);

        invService->receiveBatchLot(std::make_shared<BatchLot>("LOT-A", rxMed, sup1, Date{2027, 3, 1}, 10, 18000), today);
        invService->receiveBatchLot(std::make_shared<BatchLot>("LOT-B", rxMed, sup1, Date{2027, 9, 1}, 25, 18000), today);
        batchRepo->save(std::make_shared<BatchLot>("LOT-EXP", otcMed, sup1, Date{2026, 12, 10}, 5, 10000));
        batchRepo->save(std::make_shared<BatchLot>("LOT-NEAR", otcMed, sup1, Date{2026, 12, 28}, 12, 10000));

        ConsoleUI ui(controller, today);
        ui.start();
    } catch (const std::exception& ex) {
        std::cerr << "[LOI KHOI DONG] " << ex.what() << "\n";
        return 1;
    }
    return 0;
}