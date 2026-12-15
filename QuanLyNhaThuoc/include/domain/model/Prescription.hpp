#pragma once
#include "domain/model/Actors.hpp"
#include "domain/model/Date.hpp"
#include "exception/PharmacyExceptions.hpp"
#include <memory>
#include <string>
#include <unordered_set>

namespace pharmacy {

class Prescription {
private:
    std::string prescriptionId_;
    std::shared_ptr<Patient> patient_;
    std::string doctorLicense_;
    Date issuedDate_;
    Date validUntil_;
    std::unordered_set<std::string> prescribedMedIds_;
    bool dispensed_ = false;

public:
    Prescription(std::string id, std::shared_ptr<Patient> patient, std::string doctorLicense,
                 Date issuedDate, Date validUntil, std::unordered_set<std::string> medIds)
        : prescriptionId_(std::move(id)), patient_(std::move(patient)),
          doctorLicense_(std::move(doctorLicense)), issuedDate_(issuedDate),
          validUntil_(validUntil), prescribedMedIds_(std::move(medIds)) {
        if (validUntil_ < issuedDate_) {
            throw std::invalid_argument("Ngày hết hạn đơn không được trước ngày kê đơn.");
        }
    }

    bool isValid(const Date& today) const {
        return !dispensed_ && (issuedDate_ <= today) && (today <= validUntil_);
    }

    bool hasValidDoctorLicense() const { return !doctorLicense_.empty(); }
    bool containsMedicine(const std::string& medId) const { return prescribedMedIds_.count(medId) > 0; }

    void markAsDispensed() {
        if (dispensed_) {
            throw InvalidPrescriptionException("Đơn thuốc " + prescriptionId_ + " đã được cấp phát trước đó.");
        }
        dispensed_ = true;
    }

    const std::string& getPrescriptionId() const { return prescriptionId_; }
    std::shared_ptr<Patient> getPatient() const { return patient_; }
    bool isDispensed() const { return dispensed_; }
};

} // namespace pharmacy