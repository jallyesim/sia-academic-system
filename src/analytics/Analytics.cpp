#include "analytics/Analytics.hpp"

#include <cmath>
#include <cstddef>

#include "algorithms/Sort.hpp"

namespace sia {
namespace analytics {

namespace {

// Toleransi absolut agar rata-rata yang secara matematis sama tetap dianggap seri,
// meskipun representasi floating-point-nya berbeda (mis. 0.1+0.2 vs 0.15).
const double kRankTolerance = 1e-9;

struct StudentAccumulator {
    long long id = 0;
    std::string nim;
    std::string nama;
    double total = 0.0;
    int count = 0;
};

struct CourseAccumulator {
    std::string kode;
    std::string nama;
    double total = 0.0;
    int count = 0;
};

}  // namespace

double Analytics::averageOf(const std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }
    double total = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        total += values[i];
    }
    return total / static_cast<double>(values.size());
}

Distribution Analytics::distribute(const std::vector<double>& values) {
    Distribution result;
    for (std::size_t i = 0; i < values.size(); ++i) {
        const std::string predikat = models::predikatFromNilai(values[i]);
        if (predikat == "A") {
            ++result.a;
        } else if (predikat == "B") {
            ++result.b;
        } else if (predikat == "C") {
            ++result.c;
        } else if (predikat == "D") {
            ++result.d;
        } else {
            ++result.e;
        }
    }
    return result;
}

std::vector<RankEntry> Analytics::ranking(const std::vector<models::GradeDetail>& details) {
    std::vector<StudentAccumulator> groups;
    for (std::size_t i = 0; i < details.size(); ++i) {
        const models::GradeDetail& row = details[i];
        std::size_t found = details.size();
        for (std::size_t g = 0; g < groups.size(); ++g) {
            if (groups[g].id == row.mahasiswaId) {
                found = g;
                break;
            }
        }
        if (found == details.size()) {
            StudentAccumulator fresh;
            fresh.id = row.mahasiswaId;
            fresh.nim = row.nim;
            fresh.nama = row.namaMahasiswa;
            groups.push_back(fresh);
            found = groups.size() - 1;
        }
        groups[found].total += row.nilaiAngka;
        ++groups[found].count;
    }

    std::vector<RankEntry> result;
    for (std::size_t g = 0; g < groups.size(); ++g) {
        RankEntry entry;
        entry.mahasiswaId = groups[g].id;
        entry.nim = groups[g].nim;
        entry.nama = groups[g].nama;
        entry.average = groups[g].count > 0
                            ? groups[g].total / static_cast<double>(groups[g].count)
                            : 0.0;
        result.push_back(entry);
    }

    algorithms::mergeSort(result, [](const RankEntry& left, const RankEntry& right) {
        if (left.average != right.average) {
            return left.average > right.average;
        }
        return left.nim < right.nim;
    });

    // Competition ranking dengan toleransi. Acuan selalu rata-rata pertama pada
    // kelompok peringkat saat ini, bukan baris sebelumnya, agar toleransi tidak
    // berantai (A dekat B, B dekat C, tetapi A tidak dekat C).
    double referenceAverage = 0.0;
    for (std::size_t i = 0; i < result.size(); ++i) {
        if (i == 0 || std::fabs(referenceAverage - result[i].average) > kRankTolerance) {
            result[i].peringkat = static_cast<int>(i) + 1;
            referenceAverage = result[i].average;
        } else {
            result[i].peringkat = result[i - 1].peringkat;
        }
    }
    return result;
}

std::vector<CourseAverage> Analytics::averagePerCourse(
    const std::vector<models::GradeDetail>& details) {
    std::vector<CourseAccumulator> groups;
    for (std::size_t i = 0; i < details.size(); ++i) {
        const models::GradeDetail& row = details[i];
        std::size_t found = details.size();
        for (std::size_t g = 0; g < groups.size(); ++g) {
            if (groups[g].kode == row.kodeMataKuliah) {
                found = g;
                break;
            }
        }
        if (found == details.size()) {
            CourseAccumulator fresh;
            fresh.kode = row.kodeMataKuliah;
            fresh.nama = row.namaMataKuliah;
            groups.push_back(fresh);
            found = groups.size() - 1;
        }
        groups[found].total += row.nilaiAngka;
        ++groups[found].count;
    }

    std::vector<CourseAverage> result;
    for (std::size_t g = 0; g < groups.size(); ++g) {
        CourseAverage entry;
        entry.kode = groups[g].kode;
        entry.nama = groups[g].nama;
        entry.jumlahNilai = groups[g].count;
        entry.average = groups[g].count > 0
                            ? groups[g].total / static_cast<double>(groups[g].count)
                            : 0.0;
        result.push_back(entry);
    }

    algorithms::mergeSort(result, [](const CourseAverage& left, const CourseAverage& right) {
        return left.kode < right.kode;
    });
    return result;
}

}  // namespace analytics
}  // namespace sia
