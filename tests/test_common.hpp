#ifndef SIA_TESTS_TEST_COMMON_HPP
#define SIA_TESTS_TEST_COMMON_HPP

#include <iostream>

namespace sia {
namespace tests {

class Results {
public:
    Results() : passed_(0), failed_(0) {}

    void check(bool condition, const char* expression, const char* file, int line) {
        if (condition) {
            ++passed_;
        } else {
            ++failed_;
            std::cerr << "FAIL " << file << ":" << line << " -> " << expression << "\n";
        }
    }

    int summary(const char* suite) const {
        std::cout << suite << ": " << passed_ << " lulus, " << failed_ << " gagal\n";
        return failed_ == 0 ? 0 : 1;
    }

private:
    int passed_;
    int failed_;
};

}  // namespace tests
}  // namespace sia

#define SIA_CHECK(results, expression) \
    (results).check(static_cast<bool>(expression), #expression, __FILE__, __LINE__)

#endif  // SIA_TESTS_TEST_COMMON_HPP
