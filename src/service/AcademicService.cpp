#include "service/AcademicService.hpp"

#include <cmath>
#include <cstddef>

#include "algorithms/Search.hpp"
#include "algorithms/Sort.hpp"

namespace sia {
namespace service {

namespace {

const std::vector<std::string> kAlgorithms = {"bubble", "selection", "merge"};

template <typename T, typename Compare>
void applySort(std::vector<T>& items, const std::string& algorithm, Compare less) {
    if (algorithm == "bubble") {
        algorithms::bubbleSort(items, less);
    } else if (algorithm == "selection") {
        algorithms::selectionSort(items, less);
    } else {
        algorithms::mergeSort(items, less);
    }
}

}  // namespace

AcademicService::AcademicService(db::Database& db)
    : db_(db), students_(db), courses_(db), grades_(db) {}

models::Student AcademicService::validateStudentFields(const std::string& nim,
                                                       const std::string& nama,
                                                       const std::string& jenisKelamin,
                                                       const std::string& tanggalLahir,
                                                       const std::string& programStudi) const {
    models::Student student;
    student.nim = util::InputValidator::text(nim, "NIM", 3, 30);
    student.nama = util::InputValidator::text(nama, "Nama", 2, 100);
    student.jenisKelamin =
        util::InputValidator::choice(jenisKelamin, "Jenis kelamin", {"L", "P"});
    student.tanggalLahir = util::InputValidator::date(tanggalLahir, "Tanggal lahir");
    student.programStudi = util::InputValidator::text(programStudi, "Program studi", 2, 50);
    return student;
}

void AcademicService::validateGrade(const std::string& nim, const std::string& kode,
                                    double nilaiAngka, const std::string& tahunAkademik,
                                    models::Student& student, models::Course& course) const {
    // F6: pakai hasil trim untuk pencarian, bukan string asli. Data mahasiswa
    // dan mata kuliah disimpan dalam bentuk trim oleh validateStudentFields.
    const std::string trimmedNim = util::InputValidator::text(nim, "NIM", 3, 30);
    const std::string trimmedKode =
        util::InputValidator::text(kode, "Kode mata kuliah", 3, 20);
    if (!std::isfinite(nilaiAngka) || nilaiAngka < 0.0 || nilaiAngka > 100.0) {
        throw util::ValidationError("Nilai harus antara 0 dan 100");
    }
    util::InputValidator::tahunAkademik(tahunAkademik, "Tahun akademik");
    if (!students_.findByNim(trimmedNim, student)) {
        throw util::ValidationError("Mahasiswa dengan NIM " + trimmedNim + " tidak ditemukan");
    }
    if (!courses_.findByKode(trimmedKode, course)) {
        throw util::ValidationError("Mata kuliah dengan kode " + trimmedKode + " tidak ditemukan");
    }
}

long long AcademicService::addStudent(const std::string& nim, const std::string& nama,
                                      const std::string& jenisKelamin,
                                      const std::string& tanggalLahir,
                                      const std::string& programStudi) {
    return students_.insert(
        validateStudentFields(nim, nama, jenisKelamin, tanggalLahir, programStudi));
}

bool AcademicService::updateStudent(long long id, const std::string& nim,
                                    const std::string& nama,
                                    const std::string& jenisKelamin,
                                    const std::string& tanggalLahir,
                                    const std::string& programStudi) {
    models::Student student =
        validateStudentFields(nim, nama, jenisKelamin, tanggalLahir, programStudi);
    student.id = id;
    return students_.update(student);
}

bool AcademicService::removeStudent(long long id) {
    return students_.remove(id);
}

std::vector<models::Student> AcademicService::listStudents(const std::string& sortBy,
                                                           const std::string& algorithm) {
    util::InputValidator::choice(sortBy, "Kolom urutan", {"nim", "nama"});
    util::InputValidator::choice(algorithm, "Algoritma", kAlgorithms);
    std::vector<models::Student> result = students_.findAll();
    if (sortBy == "nama") {
        applySort(result, algorithm, [](const models::Student& a, const models::Student& b) {
            if (a.nama != b.nama) {
                return a.nama < b.nama;
            }
            return a.nim < b.nim;
        });
    } else {
        applySort(result, algorithm, [](const models::Student& a, const models::Student& b) {
            return a.nim < b.nim;
        });
    }
    return result;
}

long long AcademicService::addCourse(const std::string& kode, const std::string& nama, int sks,
                                     int semester) {
    util::InputValidator::text(kode, "Kode mata kuliah", 3, 20);
    util::InputValidator::text(nama, "Nama mata kuliah", 2, 100);
    util::InputValidator::integer(std::to_string(sks), 1, 6, "SKS");
    util::InputValidator::integer(std::to_string(semester), 1, 8, "Semester");
    models::Course course;
    course.kode = kode;
    course.nama = nama;
    course.sks = sks;
    course.semester = semester;
    return courses_.insert(course);
}

bool AcademicService::updateCourse(long long id, const std::string& kode,
                                   const std::string& nama, int sks, int semester) {
    util::InputValidator::text(kode, "Kode mata kuliah", 3, 20);
    util::InputValidator::text(nama, "Nama mata kuliah", 2, 100);
    util::InputValidator::integer(std::to_string(sks), 1, 6, "SKS");
    util::InputValidator::integer(std::to_string(semester), 1, 8, "Semester");
    models::Course course;
    course.id = id;
    course.kode = kode;
    course.nama = nama;
    course.sks = sks;
    course.semester = semester;
    return courses_.update(course);
}

bool AcademicService::removeCourse(long long id) {
    return courses_.remove(id);
}

std::vector<models::Course> AcademicService::listCourses() {
    return courses_.findAll();
}

long long AcademicService::addGrade(const std::string& nim, const std::string& kode,
                                    double nilaiAngka, const std::string& tahunAkademik) {
    models::Student student;
    models::Course course;
    validateGrade(nim, kode, nilaiAngka, tahunAkademik, student, course);
    models::Grade grade;
    grade.mahasiswaId = student.id;
    grade.mataKuliahId = course.id;
    grade.nilaiAngka = nilaiAngka;
    grade.tahunAkademik = tahunAkademik;
    return grades_.insert(grade);
}

bool AcademicService::updateGrade(long long id, const std::string& nim, const std::string& kode,
                                  double nilaiAngka, const std::string& tahunAkademik) {
    models::Grade grade;
    if (!grades_.findById(id, grade)) {
        throw util::ValidationError("Nilai dengan id " + std::to_string(id) + " tidak ditemukan");
    }
    models::Student student;
    models::Course course;
    validateGrade(nim, kode, nilaiAngka, tahunAkademik, student, course);
    grade.mahasiswaId = student.id;
    grade.mataKuliahId = course.id;
    grade.nilaiAngka = nilaiAngka;
    grade.tahunAkademik = tahunAkademik;
    return grades_.update(grade);
}

bool AcademicService::removeGrade(long long id) {
    return grades_.remove(id);
}

std::vector<models::Grade> AcademicService::listGrades() {
    return grades_.findAll();
}

std::vector<models::GradeDetail> AcademicService::listGradeDetails(
    const std::string& algorithm) {
    util::InputValidator::choice(algorithm, "Algoritma", kAlgorithms);
    std::vector<models::GradeDetail> result = grades_.findAllDetails();
    applySort(result, algorithm, [](const models::GradeDetail& a,
                                    const models::GradeDetail& b) {
        if (a.nilaiAngka != b.nilaiAngka) {
            return a.nilaiAngka < b.nilaiAngka;
        }
        return a.nim < b.nim;
    });
    return result;
}

bool AcademicService::findStudentByNim(const std::string& nim, bool useBinary,
                                       models::Student& out) {
    std::vector<models::Student> all = students_.findAll();
    if (useBinary) {
        algorithms::mergeSort(all, [](const models::Student& a, const models::Student& b) {
            return a.nim < b.nim;
        });
        int index = algorithms::binarySearch(
            all, nim, [](const models::Student& s) { return s.nim; });
        if (index < 0) {
            return false;
        }
        out = all[static_cast<std::size_t>(index)];
        return true;
    }
    int index = algorithms::linearSearch(
        all, nim, [](const models::Student& s) { return s.nim; });
    if (index < 0) {
        return false;
    }
    out = all[static_cast<std::size_t>(index)];
    return true;
}

bool AcademicService::findCourseByKode(const std::string& kode, models::Course& out) {
    return courses_.findByKode(kode, out);
}

bool AcademicService::findGradeById(long long id, models::Grade& out) {
    return grades_.findById(id, out);
}

double AcademicService::overallAverage() const {
    std::vector<models::Grade> all = grades_.findAll();
    std::vector<double> values;
    for (std::size_t i = 0; i < all.size(); ++i) {
        values.push_back(all[i].nilaiAngka);
    }
    return analytics::Analytics::averageOf(values);
}

analytics::Distribution AcademicService::distribution() const {
    std::vector<models::Grade> all = grades_.findAll();
    std::vector<double> values;
    for (std::size_t i = 0; i < all.size(); ++i) {
        values.push_back(all[i].nilaiAngka);
    }
    return analytics::Analytics::distribute(values);
}

std::vector<analytics::RankEntry> AcademicService::ranking() const {
    return analytics::Analytics::ranking(grades_.findAllDetails());
}

std::vector<analytics::CourseAverage> AcademicService::courseAverages() const {
    return analytics::Analytics::averagePerCourse(grades_.findAllDetails());
}

void AcademicService::backup(const std::string& destination) const {
    db_.backupTo(destination);
}

void AcademicService::restore(const std::string& source) {
    db_.restoreFrom(source);
}

}  // namespace service
}  // namespace sia
