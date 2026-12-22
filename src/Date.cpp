#include "Date.h"

#include <cctype>
#include <cstdio>
#include <ctime>
#include <stdexcept>

namespace {

bool isLeap(int year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

int daysInMonth(int month, int year) {
    constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 2 && isLeap(year) ? 29 : days[month - 1];
}

// Days from 1 January 0001 to 1 January of year
int daysBeforeYear(int year) {
    const int y = year - 1;
    return y * 365 + y / 4 - y / 100 + y / 400;
}

int toDay(int d, int m, int y) {
    int day = daysBeforeYear(y) - daysBeforeYear(1970) + d - 1;
    for (int month = 1; month < m; ++month) day += daysInMonth(month, y);
    return day;
}

}  // namespace

int parseDate(const std::string& text) {
    bool valid = text.size() == 10;
    for (std::size_t i = 0; valid && i < 10; ++i)
        valid = i == 2 || i == 5 ? text[i] == '-' : std::isdigit(static_cast<unsigned char>(text[i])) != 0;
    if (valid) {
        const int d = std::stoi(text.substr(0, 2)), m = std::stoi(text.substr(3, 2)), y = std::stoi(text.substr(6));
        if (y >= 1 && m >= 1 && m <= 12 && d >= 1 && d <= daysInMonth(m, y)) return toDay(d, m, y);
    }
    throw std::runtime_error("'" + text + "' is not a date. Use DD-MM-YYYY.");
}

std::string formatDate(int day) {
    int year = 1970 + day / 366;  // never too late, for days from 1970 on
    if (day < 0) year = 1;
    while (toDay(1, 1, year + 1) <= day) ++year;
    int month = 1;
    while (month < 12 && toDay(1, month + 1, year) <= day) ++month;
    char text[32];
    std::snprintf(text, sizeof text, "%02d-%02d-%04d", day - toDay(1, month, year) + 1, month, year);
    return text;
}

int today() {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    return toDay(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}
