#pragma once
#include "domain/model/Prescription.hpp"
#include "exception/PharmacyExceptions.hpp"
#include <memory>
#include <string>

namespace pharmacy {

class Medicine {
private:
    std::string medicineId_;
    std::string name_;
    std::string activeIngredient_;
    double unitPrice_;
    int minStockThreshold_;

protected:
    Medicine(std::string id, std::string name, std::string ingredient,
             double unitPrice, int minThreshold)
        : medicineId_(std::move(id)), name_(std::move(name)),
          activeIngredient_(std::move(ingredient)), unitPrice_(0.0), minStockThreshold_(0) {
        if (medicineId_.empty() || name_.empty()) {
            throw std::invalid_argument("Mã thuốc và tên thuốc không được trống.");
        }
        setUnitPrice(unitPrice);
        setMinStockThreshold(minThreshold);
    }

public:
    virtual ~Medicine() = default;

    // Đa hình: mỗi loại thuốc tự định nghĩa luật bán hàng (BR01 / BR02)
    virtual void validateSale(const std::shared_ptr<Prescription>& rx, int quantity, const Date& today) const = 0;

    const std::string& getMedicineId() const { return medicineId_; }
    const std::string& getName() const { return name_; }
    const std::string& getActiveIngredient() const { return activeIngredient_; }
    double getUnitPrice() const { return unitPrice_; }
    int getMinStockThreshold() const { return minStockThreshold_; }

    void setUnitPrice(double price) {
        if (price <= 0) throw std::invalid_argument("Đơn giá phải lớn hơn 0.");
        unitPrice_ = price;
    }

    void setMinStockThreshold(int threshold) {
        if (threshold < 0) throw std::invalid_argument("Ngưỡng tồn kho không được âm.");
        minStockThreshold_ = threshold;
    }
};

class PrescriptionMedicine : public Medicine {
private:
    std::string restrictedLevel_;
    bool requiresDoctorSignature_;

public:
    PrescriptionMedicine(std::string id, std::string name, std::string ingredient,
                         double unitPrice, int minThreshold,
                         std::string restrictedLevel = "ANTIBIOTIC", bool reqSig = true)
        : Medicine(std::move(id), std::move(name), std::move(ingredient), unitPrice, minThreshold),
          restrictedLevel_(std::move(restrictedLevel)), requiresDoctorSignature_(reqSig) {}

    void validateSale(const std::shared_ptr<Prescription>& rx, int quantity, const Date& today) const override {
        if (quantity <= 0) throw PharmacyException("Số lượng mua phải lớn hơn 0.");
        if (!rx) throw InvalidPrescriptionException("Thuốc kê đơn [" + getName() + "] bắt buộc có đơn bác sĩ.");
        if (!rx->isValid(today)) {
            throw InvalidPrescriptionException("Đơn thuốc " + rx->getPrescriptionId() + " hết hạn hoặc đã cấp phát.");
        }
        if (!rx->containsMedicine(getMedicineId())) {
            throw InvalidPrescriptionException("Thuốc [" + getName() + "] không có trong đơn.");
        }
        if (requiresDoctorSignature_ && !rx->hasValidDoctorLicense()) {
            throw InvalidPrescriptionException("Đơn thuốc thiếu mã chứng chỉ hành nghề bác sĩ.");
        }
    }
};

class OTCMedicine : public Medicine {
private:
    int maxQtyPerTransaction_;

public:
    OTCMedicine(std::string id, std::string name, std::string ingredient,
                double unitPrice, int minThreshold, int maxQty = 20)
        : Medicine(std::move(id), std::move(name), std::move(ingredient), unitPrice, minThreshold),
          maxQtyPerTransaction_(maxQty) {
        if (maxQtyPerTransaction_ <= 0) throw std::invalid_argument("Giới hạn mua tối đa phải > 0.");
    }

    void validateSale(const std::shared_ptr<Prescription>& /*rx*/, int quantity, const Date& /*today*/) const override {
        if (quantity <= 0) throw PharmacyException("Số lượng mua phải lớn hơn 0.");
        if (quantity > maxQtyPerTransaction_) {
            throw PharmacyException("Thuốc OTC [" + getName() + "] chỉ được mua tối đa " +
                                    std::to_string(maxQtyPerTransaction_) + " đơn vị/lần.");
        }
    }
};

} // namespace pharmacy