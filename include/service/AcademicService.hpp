
#ifndef SIA_SERVICE_ACADEMIC_SERVICE_HPP
#define SIA_SERVICE_ACADEMIC_SERVICE_HPP

#include <string>
#include <vector>

#include "analytics/Analytics.hpp"
#include "db/Database.hpp"
#include "models/Course.hpp"
#include "models/Grade.hpp"
#include "models/Student.hpp"
#include "repository/CourseRepository.hpp"
#include "repository/GradeRepository.hpp"
#include "repository/StudentRepository.hpp"
#include "util/InputValidator.hpp"

namespace sia {
namespace service {

class AcademicService {
public:
    explicit AcademicService(db::Database& db);

    long long addStudent(const std::string& nim, const std::string& nama,
                         const std::string& jenisKelamin, const std::string& tanggalLahir,
                         const std::string& programStudi);
    bool updateStudent(long long id, const std::string& nim, const std::string& nama,
                       const std::string& jenisKelamin, const std::string& tanggalLahir,
                       const std::string& programStudi);
    bool removeStudent(long long id);
    std::vector<models::Student> listStudents(const std::string& sortBy,
                                              const std::string& algorithm);

    long long addCourse(const std::string& kode, const std::string& nama, int sks,
                        int semester);
    bool updateCourse(long long id, const std::string& kode, const std::string& nama,
                      int sks, int semester);
    bool removeCourse(long long id);
    std::vector<models::Course> listCourses();

    long long addGrade(const std::string& nim, const std::string& kode, double nilaiAngka,
                       const std::string& tahunAkademik);
    bool updateGrade(long long id, const std::string& nim, const std::string& kode,
                     double nilaiAngka, const std::string& tahunAkademik);
    bool removeGrade(long long id);
    std::vector<models::Grade> listGrades();
    std::vector<models::GradeDetail> listGradeDetails(const std::string& algorithm);

    bool findStudentByNim(const std::string& nim, bool useBinary, models::Student& out);
    bool findCourseByKode(const std::string& kode, models::Course& out);
    bool findGradeById(long long id, models::Grade& out);

    double overallAverage() const;
    analytics::Distribution distribution() const;
    std::vector<analytics::RankEntry> ranking() const;
    std::vector<analytics::CourseAverage> courseAverages() const;

    void backup(const std::string& destination) const;
    void restore(const std::string& source);

private:
    models::Student validateStudentFields(const std::string& nim, const std::string& nama,
                                          const std::string& jenisKelamin,
                                          const std::string& tanggalLahir,
                                          const std::string& programStudi) const;

    void validateGrade(const std::string& nim, const std::string& kode, double nilaiAngka,
                       const std::string& tahunAkademik, models::Student& student,
                       models::Course& course) const;

    db::Database& db_;
    repository::StudentRepository students_;
    repository::CourseRepository courses_;
    repository::GradeRepository grades_;
};

}  // namespace service
}  // namespace sia

#endif  // SIA_SERVICE_ACADEMIC_SERVICE_HPP

