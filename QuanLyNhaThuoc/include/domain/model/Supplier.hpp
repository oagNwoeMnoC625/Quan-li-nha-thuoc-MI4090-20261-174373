// include/domain/model/Supplier.hpp
#pragma once
#include <stdexcept>
#include <string>

namespace pharmacy {

class Supplier {
private:
    std::string supplierId_;
    std::string name_;
    std::string licenseNumber_;
    std::string contactPhone_;
    bool licenseActive_;

public:
    Supplier(std::string id, std::string name, std::string license,
             std::string phone, bool active = true)
        : supplierId_(std::move(id)), name_(std::move(name)), licenseNumber_(std::move(license)),
          contactPhone_(std::move(phone)), licenseActive_(active) {
        if (supplierId_.empty()) throw std::invalid_argument("Mã nhà cung cấp không được rỗng.");
    }

    const std::string& getSupplierId() const { return supplierId_; }
    const std::string& getName() const { return name_; }
    bool isLicenseActive() const { return licenseActive_; }
    void setLicenseActive(bool active) { licenseActive_ = active; }
};

} // namespace pharmacy