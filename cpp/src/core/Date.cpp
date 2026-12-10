#include "core/Date.h"

#include <cstdio>
#include <ctime>
#include <stdexcept>
#include <tuple>

Date::Date() : Date(today()) {}

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    if (!isValid(year, month, day))
        throw std::invalid_argument("Некоректна дата");
}

bool Date::isValid(int y, int m, int d) {
    if (y < 1970 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int max = days[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    if (m == 2 && leap) max = 29;
    return d <= max;
}

Date Date::today() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    Date d(2000, 1, 1);
    d.year_ = tmv.tm_year + 1900;
    d.month_ = tmv.tm_mon + 1;
    d.day_ = tmv.tm_mday;
    return d;
}

Date Date::parse(const std::string& iso) {
    int y = 0, m = 0, d = 0;
    char extra = 0;
    // Приймаємо і "2026-11-20", і "20.11.2026".
    if (std::sscanf(iso.c_str(), "%4d-%2d-%2d%c", &y, &m, &d, &extra) == 3 ||
        std::sscanf(iso.c_str(), "%2d.%2d.%4d%c", &d, &m, &y, &extra) == 3) {
        return Date(y, m, d);
    }
    throw std::invalid_argument("Дата має бути у форматі РРРР-ММ-ДД або ДД.ММ.РРРР");
}

std::string Date::toIso() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year_, month_, day_);
    return buf;
}

std::string Date::toDisplay() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d.%02d.%04d", day_, month_, year_);
    return buf;
}

bool Date::operator<(const Date& o) const {
    return std::tie(year_, month_, day_) < std::tie(o.year_, o.month_, o.day_);
}

bool Date::operator==(const Date& o) const {
    return year_ == o.year_ && month_ == o.month_ && day_ == o.day_;
}
