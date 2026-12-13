#include <cmath>
#include <string>
#include <vector>

#include "analytics/Analytics.hpp"
#include "models/Grade.hpp"
#include "test_common.hpp"

namespace {

using sia::analytics::Analytics;
using sia::analytics::Distribution;
using sia::analytics::RankEntry;
using sia::models::GradeDetail;
using sia::tests::Results;

GradeDetail makeRow(const std::string& nim, const std::string& nama, double nilai,
                    const std::string& kode) {
    GradeDetail row;
    row.nim = nim;
    row.namaMahasiswa = nama;
    row.nilaiAngka = nilai;
    row.kodeMataKuliah = kode;
    row.namaMataKuliah = "MK " + kode;
    row.tahunAkademik = "2025/2026";
    row.mahasiswaId = static_cast<long long>(nim[nim.size() - 1] - '0');
    return row;
}

bool near(double a, double b) {
    return std::fabs(a - b) < 0.0001;
}

}  // namespace

int main() {
    Results results;

    SIA_CHECK(results, near(Analytics::averageOf(std::vector<double>()), 0.0));
    SIA_CHECK(results, near(Analytics::averageOf({60.0, 80.0, 100.0}), 80.0));

    const Distribution dist = Analytics::distribute({90.0, 75.0, 60.0, 45.0, 20.0, 85.0});
    SIA_CHECK(results, dist.a == 2);
    SIA_CHECK(results, dist.b == 1);
    SIA_CHECK(results, dist.c == 1);
    SIA_CHECK(results, dist.d == 1);
    SIA_CHECK(results, dist.e == 1);
    SIA_CHECK(results, dist.total() == 6);

    std::vector<GradeDetail> details;
    details.push_back(makeRow("20230001", "Andi", 80.0, "IF101"));
    details.push_back(makeRow("20230001", "Andi", 90.0, "IF102"));
    details.push_back(makeRow("20230002", "Budi", 85.0, "IF101"));
    details.push_back(makeRow("20230002", "Budi", 85.0, "IF102"));
    details.push_back(makeRow("20230003", "Citra", 60.0, "IF101"));

    const std::vector<RankEntry> ranks = Analytics::ranking(details);
    if (ranks.size() != 3) {
        std::cerr << "FAIL ranking: expected 3 entries, got " << ranks.size() << "\n";
        return results.summary("test_analytics");
    }
    SIA_CHECK(results, near(ranks[0].average, 85.0));
    SIA_CHECK(results, near(ranks[1].average, 85.0));
    SIA_CHECK(results, near(ranks[2].average, 60.0));
    SIA_CHECK(results, ranks[0].peringkat == 1);
    SIA_CHECK(results, ranks[1].peringkat == 1);
    SIA_CHECK(results, ranks[2].peringkat == 3);
    // W7: tie harus deterministik menurut NIM (20230001 < 20230002).
    SIA_CHECK(results, ranks[0].nim == "20230001");
    SIA_CHECK(results, ranks[1].nim == "20230002");

    // W6: rata-rata yang secara matematis sama harus seri meskipun representasi
    // floating-point-nya berbeda.
    std::vector<GradeDetail> fractional;
    fractional.push_back(makeRow("20231001", "Andi", 0.1, "IF201"));
    fractional.push_back(makeRow("20231001", "Andi", 0.2, "IF202"));
    fractional.push_back(makeRow("20231002", "Budi", 0.15, "IF201"));

    const std::vector<RankEntry> fractionalRanks = Analytics::ranking(fractional);
    SIA_CHECK(results, fractionalRanks.size() == 2);
    SIA_CHECK(results, near(fractionalRanks[0].average, 0.15));
    SIA_CHECK(results, near(fractionalRanks[1].average, 0.15));
    SIA_CHECK(results, fractionalRanks[0].peringkat == 1);
    SIA_CHECK(results, fractionalRanks[1].peringkat == 1);

    // NIM menjaga urutan deterministik saat rata-rata benar-benar sama.
    std::vector<GradeDetail> nimTie;
    nimTie.push_back(makeRow("20232005", "Eka", 70.0, "IF301"));
    nimTie.push_back(makeRow("20232004", "Dewi", 70.0, "IF301"));

    const std::vector<RankEntry> nimTieRanks = Analytics::ranking(nimTie);
    SIA_CHECK(results, nimTieRanks.size() == 2);
    SIA_CHECK(results, nimTieRanks[0].nim == "20232004");
    SIA_CHECK(results, nimTieRanks[1].nim == "20232005");
    SIA_CHECK(results, nimTieRanks[0].peringkat == 1);
    SIA_CHECK(results, nimTieRanks[1].peringkat == 1);

    // Selisih di atas toleransi bukan seri.
    std::vector<GradeDetail> distinctAverages;
    distinctAverages.push_back(makeRow("20233006", "Fajar", 70.0, "IF401"));
    distinctAverages.push_back(makeRow("20233007", "Gita", 70.000000002, "IF401"));

    const std::vector<RankEntry> distinctRanks = Analytics::ranking(distinctAverages);
    SIA_CHECK(results, distinctRanks.size() == 2);
    SIA_CHECK(results, distinctRanks[0].peringkat == 1);
    SIA_CHECK(results, distinctRanks[1].peringkat == 2);

    // Toleransi tidak boleh berantai: A dekat B dan B dekat C, tetapi A tidak dekat C.
    std::vector<GradeDetail> chained;
    chained.push_back(makeRow("20234008", "Hana", 60.0, "IF501"));
    chained.push_back(makeRow("20234009", "Indra", 60.0000000008, "IF501"));
    chained.push_back(makeRow("20234010", "Joko", 60.0000000016, "IF501"));

    const std::vector<RankEntry> chainedRanks = Analytics::ranking(chained);
    SIA_CHECK(results, chainedRanks.size() == 3);
    SIA_CHECK(results, chainedRanks[0].peringkat == 1);
    SIA_CHECK(results, chainedRanks[1].peringkat == 1);
    SIA_CHECK(results, chainedRanks[2].peringkat == 3);

    const std::vector<sia::analytics::CourseAverage> courses =
        Analytics::averagePerCourse(details);
    SIA_CHECK(results, courses.size() == 2);
    SIA_CHECK(results, courses[0].kode == "IF101");
    SIA_CHECK(results, near(courses[0].average, 75.0));
    SIA_CHECK(results, near(courses[1].average, 87.5));

    SIA_CHECK(results, sia::models::predikatFromNilai(85.0) == "A");
    SIA_CHECK(results, sia::models::predikatFromNilai(84.9) == "B");
    SIA_CHECK(results, sia::models::predikatFromNilai(39.9) == "E");

    // W7: batas tepat tiap predikat dan bobotnya.
    SIA_CHECK(results, sia::models::predikatFromNilai(70.0) == "B");
    SIA_CHECK(results, sia::models::predikatFromNilai(69.9999) == "C");
    SIA_CHECK(results, sia::models::predikatFromNilai(55.0) == "C");
    SIA_CHECK(results, sia::models::predikatFromNilai(54.9999) == "D");
    SIA_CHECK(results, sia::models::predikatFromNilai(40.0) == "D");
    SIA_CHECK(results, sia::models::bobotFromPredikat("A") == 4.0);
    SIA_CHECK(results, sia::models::bobotFromPredikat("B") == 3.0);
    SIA_CHECK(results, sia::models::bobotFromPredikat("C") == 2.0);
    SIA_CHECK(results, sia::models::bobotFromPredikat("D") == 1.0);
    SIA_CHECK(results, sia::models::bobotFromPredikat("E") == 0.0);
    SIA_CHECK(results, sia::models::bobotFromPredikat("?") == 0.0);

    return results.summary("test_analytics");
}
