#pragma once
#include "exception/PharmacyExceptions.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>

namespace pharmacy {

class AppConfig {
private:
    std::unordered_map<std::string, std::string> props_;

public:
    explicit AppConfig(const std::filesystem::path& filePath = "config/app.conf") {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            // Giá trị mặc định an toàn nếu chạy test không kèm file
            props_["data.dir"] = "data";
            props_["batches.file"] = "batches.csv";
            props_["expiry.warning.days"] = "30";
            props_["import.min.shelf.life.days"] = "60";
            props_["insurance.default.coverage"] = "0.80";
            return;
        }
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            auto pos = line.find('=');
            if (pos != std::string::npos) {
                props_[line.substr(0, pos)] = line.substr(pos + 1);
            }
        }
    }

    std::filesystem::path getBatchesFilePath() const {
        return std::filesystem::path(getString("data.dir", "data")) /
               getString("batches.file", "batches.csv");
    }

    int getExpiryWarningDays() const { return std::stoi(getString("expiry.warning.days", "30")); }
    int getMinImportShelfLifeDays() const { return std::stoi(getString("import.min.shelf.life.days", "60")); }
    double getInsuranceCoverage() const { return std::stod(getString("insurance.default.coverage", "0.80")); }

private:
    std::string getString(const std::string& key, const std::string& defVal) const {
        auto it = props_.find(key);
        return it != props_.end() ? it->second : defVal;
    }
};

} // namespace pharmacy