#pragma once
#include "domain/model/Date.hpp"
#include "ui/PharmacyController.hpp"
#include <memory>
#include <string>

namespace pharmacy {

class ConsoleUI {
private:
    std::shared_ptr<PharmacyController> controller_;
    Date currentDate_;

    // Các hàm tiện ích nhập liệu an toàn (tránh trôi lệnh và crash khi nhập sai kiểu)
    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt) const;
    double readDouble(const std::string& prompt) const;
    bool readYesNo(const std::string& prompt) const;

    // Các màn hình chức năng tương ứng với Menu
    void renderMenu() const;
    void showInventoryScreen() const;
    void showReceiveBatchScreen();
    void showRegisterPrescriptionScreen();
    void showCreateInvoiceScreen();
    void showExpiryScanScreen();
    void showQuarantineScreen();

public:
    ConsoleUI(std::shared_ptr<PharmacyController> controller, Date currentDate);
    void start();
};

} // namespace pharmacy