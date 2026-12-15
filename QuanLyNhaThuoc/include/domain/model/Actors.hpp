// include/domain/model/Actors.hpp
#pragma once
#include <string>

namespace pharmacy {

class Patient {
private:
    std::string patientId_;
    std::string fullName_;
    std::string phoneNumber_;
    std::string insuranceCode_;
    std::string allergyNotes_;

public:
    Patient(std::string id, std::string name, std::string phone,
            std::string insuranceCode = "", std::string allergyNotes = "Không")
        : patientId_(std::move(id)), fullName_(std::move(name)), phoneNumber_(std::move(phone)),
          insuranceCode_(std::move(insuranceCode)), allergyNotes_(std::move(allergyNotes)) {}

    bool hasValidInsurance() const { return !insuranceCode_.empty(); }
    const std::string& getPatientId() const { return patientId_; }
    const std::string& getFullName() const { return fullName_; }
    const std::string& getPhoneNumber() const { return phoneNumber_; }
};

class Pharmacist {
private:
    std::string staffId_;
    std::string fullName_;
    std::string licenseCode_;

public:
    Pharmacist(std::string id, std::string name, std::string license)
        : staffId_(std::move(id)), fullName_(std::move(name)), licenseCode_(std::move(license)) {}

    std::string getDisplaySignature() const { return fullName_ + " (CCHN: " + licenseCode_ + ")"; }
    const std::string& getStaffId() const { return staffId_; }
    const std::string& getFullName() const { return fullName_; }
};

} // namespace pharmacy