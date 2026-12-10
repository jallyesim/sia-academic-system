#include <string>

#include "test_common.hpp"
#include "util/InputValidator.hpp"

namespace {

using sia::tests::Results;
using sia::util::InputValidator;
using sia::util::ValidationError;

bool idThrows(const std::string& value) {
    try {
        InputValidator::id(value, "ID");
        return false;
    } catch (const ValidationError&) {
        return true;
    }
}

bool modeThrows(const std::string& value) {
    try {
        InputValidator::searchMode(value, "Mode pencarian");
        return false;
    } catch (const ValidationError&) {
        return true;
    }
}

bool dateThrows(const std::string& value) {
    try {
        InputValidator::date(value, "Tanggal lahir");
        return false;
    } catch (const ValidationError&) {
        return true;
    }
}

}  // namespace

int main() {
    Results results;

    // ID posisional: valid dipakai, salah format harus ditolak (tidak diabaikan).
    SIA_CHECK(results, InputValidator::id("5", "ID") == 5);
    SIA_CHECK(results, InputValidator::id("123", "ID") == 123);
    SIA_CHECK(results, idThrows("abc"));
    SIA_CHECK(results, idThrows("5x"));
    SIA_CHECK(results, idThrows("0"));
    SIA_CHECK(results, idThrows("-1"));
    SIA_CHECK(results, idThrows(""));
    SIA_CHECK(results, idThrows("999999999999999999999999"));

    // Mode pencarian: kosong = linear, hanya "linear"/"binary" yang diterima.
    SIA_CHECK(results, InputValidator::searchMode("", "Mode pencarian") == false);
    SIA_CHECK(results, InputValidator::searchMode("linear", "Mode pencarian") == false);
    SIA_CHECK(results, InputValidator::searchMode("binary", "Mode pencarian") == true);
    SIA_CHECK(results, modeThrows("BINARY"));
    SIA_CHECK(results, modeThrows("binaryx"));

    // Tanggal lahir: format YYYY-MM-DD + kalender Gregorian (termasuk kabisat).
    SIA_CHECK(results, InputValidator::date("2005-03-12", "Tanggal lahir") == "2005-03-12");
    SIA_CHECK(results, InputValidator::date("2024-02-29", "Tanggal lahir") == "2024-02-29");
    SIA_CHECK(results, InputValidator::date("2000-02-29", "Tanggal lahir") == "2000-02-29");
    SIA_CHECK(results, InputValidator::date("2023-04-30", "Tanggal lahir") == "2023-04-30");
    SIA_CHECK(results, dateThrows("1900-02-29"));
    SIA_CHECK(results, dateThrows("2023-02-29"));
    SIA_CHECK(results, dateThrows("2023-02-30"));
    SIA_CHECK(results, dateThrows("2023-02-31"));
    SIA_CHECK(results, dateThrows("2023-04-31"));
    SIA_CHECK(results, dateThrows("2023-06-31"));
    SIA_CHECK(results, dateThrows("2023-13-01"));
    SIA_CHECK(results, dateThrows("2023-01-32"));
    SIA_CHECK(results, dateThrows("2023-1-5"));
    SIA_CHECK(results, dateThrows("31-02-2023"));
    SIA_CHECK(results, InputValidator::date("", "Tanggal lahir").empty());

    return results.summary("test_cli_args");
}
