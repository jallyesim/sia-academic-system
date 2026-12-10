#ifndef SIA_ANALYTICS_ANALYTICS_HPP
#define SIA_ANALYTICS_ANALYTICS_HPP

#include <string>
#include <vector>

#include "models/Grade.hpp"

namespace sia {
namespace analytics {

struct Distribution {
    int a = 0;
    int b = 0;
    int c = 0;
    int d = 0;
    int e = 0;

    int total() const noexcept { return a + b + c + d + e; }
};

struct RankEntry {
    long long mahasiswaId = 0;
    std::string nim;
    std::string nama;
    double average = 0.0;
    int peringkat = 0;
};

struct CourseAverage {
    std::string kode;
    std::string nama;
    double average = 0.0;
    int jumlahNilai = 0;
};

class Analytics {
public:
    static double averageOf(const std::vector<double>& values);
    static Distribution distribute(const std::vector<double>& values);
    static std::vector<RankEntry> ranking(const std::vector<models::GradeDetail>& details);
    static std::vector<CourseAverage> averagePerCourse(
        const std::vector<models::GradeDetail>& details);
};

}  // namespace analytics
}  // namespace sia

#endif  // SIA_ANALYTICS_ANALYTICS_HPP
