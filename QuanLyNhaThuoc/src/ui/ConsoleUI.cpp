#include "ui/ConsoleUI.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include <vector>

namespace pharmacy {

ConsoleUI::ConsoleUI(std::shared_ptr<PharmacyController> controller, Date currentDate)
    : controller_(std::move(controller)), currentDate_(currentDate) {}

std::string ConsoleUI::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string input;
    std::getline(std::cin, input);
    return input;
}

int ConsoleUI::readInt(const std::string& prompt) const {
    while (true) {
        std::string line = readLine(prompt);
        try {
            size_t idx = 0;
            int val = std::stoi(line, &idx);
            if (idx == line.size()) return val;
        } catch (...) {}
        std::cout << "  -> Vui long nhap so nguyen hop le.\n";
    }
}

double ConsoleUI::readDouble(const std::string& prompt) const {
    while (true) {
        std::string line = readLine(prompt);
        try {
            size_t idx = 0;
            double val = std::stod(line, &idx);
            if (idx == line.size()) return val;
        } catch (...) {}
        std::cout << "  -> Vui long nhap so thuc hop le.\n";
    }
}

bool ConsoleUI::readYesNo(const std::string& prompt) const {
    std::string ans = readLine(prompt + " (y/n): ");
    return !ans.empty() && (ans[0] == 'y' || ans[0] == 'Y');
}

void ConsoleUI::renderMenu() const {
    std::cout << "\n==========================================================\n"
              << "  HE THONG QUAN LY NHA THUOC (Ngay: " << currentDate_.toString() << ")\n"
              << "  Duoc si truc: " << controller_->getActivePharmacist()->getDisplaySignature() << "\n"
              << "==========================================================\n"
              << "  1. Xem danh muc thuoc & Ton kho theo lo (BatchLot)\n"
              << "  2. Nhap lo thuoc moi tu Nha cung cap (UC01)\n"
              << "  3. Dang ky don thuoc bac si (UC02)\n"
              << "  4. Ban thuoc & Lap hoa don FEFO (UC03)\n"
              << "  5. Quet han su dung & Canh bao Observer (UC04)\n"
              << "  6. Cach ly lo thuoc loi & Truy xuat hoa don (UC05)\n"
              << "  0. Thoat chuong trinh\n"
              << "----------------------------------------------------------\n";
}

void ConsoleUI::showInventoryScreen() const {
    std::cout << "\n--- DANH MUC THUOC ---\n";
    std::cout << std::left << std::setw(12) << "Ma Thuoc"
              << std::setw(22) << "Ten Thuoc"
              << std::setw(18) << "Hoat Chat"
              << std::right << std::setw(12) << "Gia Ban\n";
    std::cout << std::string(64, '-') << "\n";
    for (const auto& med : controller_->getAllMedicines()) {
        std::cout << std::left << std::setw(12) << med->getMedicineId()
                  << std::setw(22) << med->getName()
                  << std::setw(18) << med->getActiveIngredient()
                  << std::right << std::setw(12) << std::fixed << std::setprecision(0)
                  << med->getUnitPrice() << "\n";
    }

    std::cout << "\n--- TON KHO THEO LO (BATCHLOT) ---\n";
    std::cout << std::left << std::setw(14) << "So Lo"
              << std::setw(12) << "Ma Thuoc"
              << std::setw(14) << "Han Dung"
              << std::right << std::setw(8) << "Ton"
              << "  " << std::left << std::setw(14) << "Trang Thai\n";
    std::cout << std::string(64, '-') << "\n";
    for (const auto& lot : controller_->getAllBatches()) {
        std::cout << std::left << std::setw(14) << lot->getBatchNumber()
                  << std::setw(12) << lot->getMedicine()->getMedicineId()
                  << std::setw(14) << lot->getExpiryDate().toString()
                  << std::right << std::setw(8) << lot->getQuantityAvailable()
                  << "  " << std::left << std::setw(14) << toString(lot->getStatus()) << "\n";
    }
}

void ConsoleUI::showReceiveBatchScreen() {
    std::cout << "\n--- NHAP LO THUOC MOI ---\n";
    std::string batchNo = readLine("So lo (vd LOT-NEW01): ");
    std::string medId = readLine("Ma thuoc (vd MED-RX01 / MED-OTC01): ");
    std::string supId = readLine("Ma nha cung cap (vd SUP-01): ");
    std::string expIso = readLine("Han su dung (YYYY-MM-DD): ");
    int qty = readInt("So luong nhap: ");
    double price = readDouble("Gia nhap moi don vi (VND): ");

    ActionResult res = controller_->handleReceiveBatch(
        batchNo, medId, supId, expIso, qty, price, currentDate_);
    std::cout << (res.success ? "[OK] " : "") << res.message << "\n";
}

void ConsoleUI::showRegisterPrescriptionScreen() {
    std::cout << "\n--- DANG KY DON THUOC BAC SI ---\n";
    std::string rxId = readLine("Ma don thuoc (vd RX-200): ");
    std::string patId = readLine("Ma benh nhan (vd BN-01): ");
    std::string docLic = readLine("Ma CCHN bac si (vd BS-8821): ");
    std::string validUntil = readLine("Hieu luc den ngay (YYYY-MM-DD): ");
    std::string medsLine = readLine("Cac ma thuoc trong don (cach nhau boi dau phay, vd MED-RX01): ");

    std::unordered_set<std::string> medIds;
    std::stringstream ss(medsLine);
    std::string token;
    while (std::getline(ss, token, ',')) {
        // Bỏ khoảng trắng đầu cuối
        size_t start = token.find_first_not_of(" \t");
        size_t end = token.find_last_not_of(" \t");
        if (start != std::string::npos) {
            medIds.insert(token.substr(start, end - start + 1));
        }
    }

    ActionResult res = controller_->handleRegisterPrescription(
        rxId, patId, docLic, currentDate_, validUntil, medIds);
    std::cout << (res.success ? "[OK] " : "") << res.message << "\n";
}

void ConsoleUI::showCreateInvoiceScreen() {
    std::cout << "\n--- BAN THUOC & LAP HOA DON ---\n";
    std::string patId = readLine("Ma benh nhan (de trong neu khach vang lai): ");
    std::string rxId = readLine("Ma don thuoc (de trong neu mua thuoc OTC): ");

    std::vector<std::pair<std::string, int>> cart;
    while (true) {
        std::string medId = readLine("Nhap ma thuoc can mua (nhap 'done' de ket thuc gio hang): ");
        if (medId == "done" || medId.empty()) break;
        int qty = readInt("So luong mua: ");
        cart.emplace_back(medId, qty);
    }

    bool useInsurance = readYesNo("Ap dung Bao hiem y te (BHYT)?");
    ActionResult res = controller_->handleCreateInvoice(patId, rxId, cart, useInsurance, currentDate_);
    std::cout << "\n" << res.message << "\n";
}

void ConsoleUI::showExpiryScanScreen() {
    std::cout << "\n--- QUET HAN SU DUNG & CANH BAO (OBSERVER) ---\n";
    ActionResult res = controller_->handleExpiryScan(currentDate_);
    std::cout << res.message << "\n";
}

void ConsoleUI::showQuarantineScreen() {
    std::cout << "\n--- CACH LY LO THUOC LOI & TRUY XUAT ---\n";
    std::string batchNo = readLine("Nhap so lo can cach ly (vd LOT-A): ");
    ActionResult res = controller_->handleQuarantineAndTrace(batchNo);
    std::cout << res.message << "\n";
}

void ConsoleUI::start() {
    while (true) {
        renderMenu();
        int choice = readInt("Chon chuc nang (0-6): ");
        switch (choice) {
            case 1: showInventoryScreen(); break;
            case 2: showReceiveBatchScreen(); break;
            case 3: showRegisterPrescriptionScreen(); break;
            case 4: showCreateInvoiceScreen(); break;
            case 5: showExpiryScanScreen(); break;
            case 6: showQuarantineScreen(); break;
            case 0:
                std::cout << "Tam biet!\n";
                return;
            default:
                std::cout << "Lua chon khong hop le.\n";
                break;
        }
    }
}

} // namespace pharmacy