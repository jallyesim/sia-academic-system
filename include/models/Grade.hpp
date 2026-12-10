#ifndef SIA_MODELS_GRADE_HPP
#define SIA_MODELS_GRADE_HPP

#include <string>

namespace sia {
namespace models {

struct Grade {
    long long id = 0;
    long long mahasiswaId = 0;
    long long mataKuliahId = 0;
    double nilaiAngka = 0.0;
    std::string tahunAkademik;
};

// Baris hasil JOIN yang dipakai analytics dan tampilan CLI.
struct GradeDetail {
    long long gradeId = 0;
    long long mahasiswaId = 0;
    std::string nim;
    std::string namaMahasiswa;
    long long mataKuliahId = 0;
    std::string kodeMataKuliah;
    std::string namaMataKuliah;
    double nilaiAngka = 0.0;
    std::string tahunAkademik;
};

std::string predikatFromNilai(double nilaiAngka);
double bobotFromPredikat(const std::string& predikat);

}  // namespace models
}  // namespace sia

#endif  // SIA_MODELS_GRADE_HPP
