#ifndef SIA_UTIL_INPUT_VALIDATOR_HPP
#define SIA_UTIL_INPUT_VALIDATOR_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace sia {
namespace util {

class ValidationError : public std::runtime_error {
public:
    explicit ValidationError(const std::string& message);
};

class InputValidator {
public:
    static std::string text(const std::string& value, const std::string& field,
                            std::size_t minLength, std::size_t maxLength);
    static long long id(const std::string& value, const std::string& field);
    static int integer(const std::string& value, int minimum, int maximum,
                       const std::string& field);
    static double real(const std::string& value, double minimum, double maximum,
                       const std::string& field);
    static std::string choice(const std::string& value, const std::string& field,
                              const std::vector<std::string>& allowed);
    static bool searchMode(const std::string& value, const std::string& field);
    static std::string date(const std::string& value, const std::string& field);
    static std::string tahunAkademik(const std::string& value, const std::string& field);
};

}  // namespace util
}  // namespace sia

#endif  // SIA_UTIL_INPUT_VALIDATOR_HPP
