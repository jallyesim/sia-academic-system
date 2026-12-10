#include "util/InputValidator.hpp"

#include <cmath>
#include <string>

namespace sia {
namespace util {

namespace {

std::string trim(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return std::string();
    }
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool allDigits(const std::string& value, std::size_t begin, std::size_t count) {
    if (begin + count > value.size()) {
        return false;
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (value[begin + i] < '0' || value[begin + i] > '9') {
            return false;
        }
    }
    return true;
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

}  // namespace

ValidationError::ValidationError(const std::string& message) : std::runtime_error(message) {}

long long InputValidator::id(const std::string& value, const std::string& field) {
    std::size_t consumed = 0;
    long long parsed = 0;
    try {
        parsed = std::stoll(value, &consumed);
    } catch (...) {
        throw ValidationError(field + " harus berupa bilangan bulat");
    }
    if (consumed != value.size() || parsed <= 0) {
        throw ValidationError(field + " tidak valid");
    }
    return parsed;
}

std::string InputValidator::text(const std::string& value, const std::string& field,
                                 std::size_t minLength, std::size_t maxLength) {
    const std::string result = trim(value);
    if (result.size() < minLength || result.size() > maxLength) {
        throw ValidationError(field + " harus " + std::to_string(minLength) + "-" +
                             std::to_string(maxLength) + " karakter");
    }
    return result;
}

int InputValidator::integer(const std::string& value, int minimum, int maximum,
                            const std::string& field) {
    std::size_t consumed = 0;
    int parsed = 0;
    try {
        parsed = std::stoi(value, &consumed);
    } catch (...) {
        throw ValidationError(field + " harus berupa bilangan bulat");
    }
    if (consumed != value.size()) {
        throw ValidationError(field + " mengandung karakter tidak valid");
    }
    if (parsed < minimum || parsed > maximum) {
        throw ValidationError(field + " harus antara " + std::to_string(minimum) + " dan " +
                             std::to_string(maximum));
    }
    return parsed;
}

double InputValidator::real(const std::string& value, double minimum, double maximum,
                            const std::string& field) {
    std::size_t consumed = 0;
    double parsed = 0.0;
    try {
        parsed = std::stod(value, &consumed);
    } catch (...) {
        throw ValidationError(field + " harus berupa bilangan");
    }
    if (consumed != value.size() || !std::isfinite(parsed)) {
        throw ValidationError(field + " tidak valid");
    }
    if (parsed < minimum || parsed > maximum) {
        throw ValidationError(field + " harus antara " + std::to_string(minimum) + " dan " +
                             std::to_string(maximum));
    }
    return parsed;
}

std::string InputValidator::choice(const std::string& value, const std::string& field,
                                   const std::vector<std::string>& allowed) {
    for (std::size_t i = 0; i < allowed.size(); ++i) {
        if (value == allowed[i]) {
            return value;
        }
    }
    std::string options;
    for (std::size_t i = 0; i < allowed.size(); ++i) {
        if (i != 0) {
            options += ", ";
        }
        options += allowed[i];
    }
    throw ValidationError(field + " harus salah satu dari: " + options);
}

bool InputValidator::searchMode(const std::string& value, const std::string& field) {
    if (value.empty()) {
        return false;
    }
    return choice(value, field, {"linear", "binary"}) == "binary";
}

std::string InputValidator::date(const std::string& value, const std::string& field) {
    if (value.empty()) {
        return value;
    }
    if (value.size() != 10 || value[4] != '-' || value[7] != '-' ||
        !allDigits(value, 0, 4) || !allDigits(value, 5, 2) || !allDigits(value, 8, 2)) {
        throw ValidationError(field + " harus berformat YYYY-MM-DD");
    }
    const int month = integer(value.substr(5, 2), 1, 12, "Bulan");
    const int day = integer(value.substr(8, 2), 1, 31, "Hari");
    const int year = integer(value.substr(0, 4), 0, 9999, "Tahun");
    if (day > daysInMonth(year, month)) {
        throw ValidationError(field + " bukan tanggal yang valid");
    }
    return value;
}

std::string InputValidator::tahunAkademik(const std::string& value, const std::string& field) {
    if (value.size() != 9 || value[4] != '/' || !allDigits(value, 0, 4) ||
        !allDigits(value, 5, 4)) {
        throw ValidationError(field + " harus berformat YYYY/YYYY");
    }
    const int first = integer(value.substr(0, 4), 1900, 2100, "Tahun awal");
    const int second = integer(value.substr(5, 4), 1900, 2100, "Tahun akhir");
    if (second != first + 1) {
        throw ValidationError(field + " harus berselisih satu tahun, misalnya 2025/2026");
    }
    return value;
}

}  // namespace util
}  // namespace sia
