#pragma once
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace pharmacy {

struct Date {
    int year = 2026;
    int month = 1;
    int day = 1;

    static Date parse(const std::string& isoDate) {
        Date d{};
        char sep1 = 0, sep2 = 0;
        std::istringstream iss(isoDate);
        if (!(iss >> d.year >> sep1 >> d.month >> sep2 >> d.day) || sep1 != '-' || sep2 != '-') {
            throw std::invalid_argument("Định dạng ngày phải là YYYY-MM-DD: " + isoDate);
        }
        return d;
    }

    // Chuyển ngày lịch sang số ngày tuyệt đối (thuật toán civil-to-days chính xác)
    long long toEpochDays() const {
        int y = year - (month <= 2 ? 1 : 0);
        int era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = static_cast<unsigned>(y - era * 400);
        unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097LL + static_cast<long long>(doe) - 719468LL;
    }

    static long long daysBetween(const Date& from, const Date& to) {
        return to.toEpochDays() - from.toEpochDays();
    }

    std::string toString() const {
        std::ostringstream oss;
        oss << std::setfill('0') << std::setw(4) << year << "-"
            << std::setw(2) << month << "-" << std::setw(2) << day;
        return oss.str();
    }

    bool operator<(const Date& o) const { return toEpochDays() < o.toEpochDays(); }
    bool operator<=(const Date& o) const { return toEpochDays() <= o.toEpochDays(); }
    bool operator>(const Date& o) const { return toEpochDays() > o.toEpochDays(); }
    bool operator==(const Date& o) const { return toEpochDays() == o.toEpochDays(); }
};

} // namespace pharmacy