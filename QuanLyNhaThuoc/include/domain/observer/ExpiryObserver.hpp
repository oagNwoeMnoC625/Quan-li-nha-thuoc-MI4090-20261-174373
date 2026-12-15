#pragma once
#include "domain/model/BatchLot.hpp"
#include <iostream>
#include <memory>
#include <vector>

namespace pharmacy {

struct ExpiryAlertEvent {
    std::shared_ptr<BatchLot> batchLot;
    AlertType alertType;
    long long daysRemaining;
};

class ExpiryObserver {
public:
    virtual ~ExpiryObserver() = default;
    virtual void onExpiryAlert(const ExpiryAlertEvent& event) = 0;
};

class ExpiryAlertManager {
private:
    std::vector<std::shared_ptr<ExpiryObserver>> observers_;

public:
    void subscribe(std::shared_ptr<ExpiryObserver> observer) {
        observers_.push_back(std::move(observer));
    }

    void notifyAll(const ExpiryAlertEvent& event) const {
        for (const auto& obs : observers_) {
            obs->onExpiryAlert(event);
        }
    }
};

class ConsoleAlertObserver : public ExpiryObserver {
public:
    void onExpiryAlert(const ExpiryAlertEvent& event) override {
        std::string level = (event.alertType == AlertType::EXPIRED) ? "HET HAN" : "CAN HAN";
        std::cout << "[CANH BAO " << level << "] Lo: " << event.batchLot->getBatchNumber()
                  << " | Thuoc: " << event.batchLot->getMedicine()->getName()
                  << " | Con lai: " << event.daysRemaining << " ngay\n";
    }
};

class AutoQuarantineObserver : public ExpiryObserver {
public:
    void onExpiryAlert(const ExpiryAlertEvent& event) override {
        if (event.alertType == AlertType::EXPIRED) {
            event.batchLot->quarantine();
        }
    }
};

} // namespace pharmacy