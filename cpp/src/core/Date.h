#pragma once
// Проста календарна дата з валідацією (формат ISO: РРРР-ММ-ДД).
#include <string>

class Date {
public:
    Date();                                   // сьогоднішня дата
    Date(int year, int month, int day);       // кидає std::invalid_argument

    static Date today();
    static Date parse(const std::string& iso); // "2026-11-20", кидає при помилці
    static bool isValid(int year, int month, int day);

    int year() const  { return year_; }
    int month() const { return month_; }
    int day() const   { return day_; }

    std::string toIso() const;      // 2026-11-20
    std::string toDisplay() const;  // 20.11.2026

    bool operator<(const Date& o) const;
    bool operator==(const Date& o) const;
    bool operator>(const Date& o) const { return o < *this; }

private:
    int year_;
    int month_;
    int day_;
};
