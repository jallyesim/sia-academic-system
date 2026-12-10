#include <cstdio>
#include <limits>
#include <string>

#include "db/Database.hpp"
#include "models/Course.hpp"
#include "models/Grade.hpp"
#include "models/Student.hpp"
#include "repository/CourseRepository.hpp"
#include "repository/GradeRepository.hpp"
#include "repository/StudentRepository.hpp"
#include "service/AcademicService.hpp"
#include "test_common.hpp"
#include "util/InputValidator.hpp"

namespace {

using sia::db::Database;
using sia::db::DbError;
using sia::models::Course;
using sia::models::Grade;
using sia::models::Student;
using sia::repository::CourseRepository;
using sia::repository::GradeRepository;
using sia::repository::StudentRepository;
using sia::service::AcademicService;
using sia::tests::Results;
using sia::util::ValidationError;

void removeDatabaseFiles(const std::string& base) {
    std::remove(base.c_str());
    std::remove((base + "-wal").c_str());
    std::remove((base + "-shm").c_str());
}

bool addGradeThrowsValidation(AcademicService& service, const std::string& nim,
                              const std::string& kode, double nilai) {
    try {
        service.addGrade(nim, kode, nilai, "2023/2024");
        return false;
    } catch (const ValidationError&) {
        return true;
    } catch (const DbError&) {
        return false;
    }
}

}  // namespace

int main() {
    Results results;
    const std::string dbPath = "build/test_sia.db";
    const std::string backupPath = "build/test_backup.db";
    removeDatabaseFiles(dbPath);
    removeDatabaseFiles(backupPath);

    {
        Database db(dbPath);
        db.executeScriptFile("sql/schema.sql");

        SIA_CHECK(results, db.hasTable("mahasiswa"));
        SIA_CHECK(results, db.hasTable("mata_kuliah"));
        SIA_CHECK(results, db.hasTable("nilai"));
        SIA_CHECK(results, db.integrityCheck() == "ok");

        StudentRepository students(db);
        CourseRepository courses(db);
        GradeRepository grades(db);

        Student student;
        student.nim = "20239999";
        student.nama = "Uji Coba";
        student.jenisKelamin = "L";
        student.programStudi = "Informatika";
        const long long studentId = students.insert(student);
        SIA_CHECK(results, studentId > 0);

        Student found;
        SIA_CHECK(results, students.findByNim("20239999", found));
        SIA_CHECK(results, found.nama == "Uji Coba");

        bool duplicateRejected = false;
        try {
            students.insert(student);
        } catch (const DbError&) {
            duplicateRejected = true;
        }
        SIA_CHECK(results, duplicateRejected);

        Course course;
        course.kode = "IF999";
        course.nama = "Mata Kuliah Uji";
        course.sks = 3;
        course.semester = 5;
        const long long courseId = courses.insert(course);
        SIA_CHECK(results, courseId > 0);

        Grade grade;
        grade.mahasiswaId = studentId;
        grade.mataKuliahId = courseId;
        grade.nilaiAngka = 87.5;
        grade.tahunAkademik = "2025/2026";
        const long long gradeId = grades.insert(grade);
        SIA_CHECK(results, gradeId > 0);
        SIA_CHECK(results, grades.findAll().size() == 1);

        Grade badGrade;
        badGrade.mahasiswaId = 999999;
        badGrade.mataKuliahId = courseId;
        badGrade.nilaiAngka = 80.0;
        badGrade.tahunAkademik = "2025/2026";
        bool foreignKeyRejected = false;
        try {
            grades.insert(badGrade);
        } catch (const DbError&) {
            foreignKeyRejected = true;
        }
        SIA_CHECK(results, foreignKeyRejected);

        Grade updated;
        SIA_CHECK(results, grades.findById(gradeId, updated));
        updated.nilaiAngka = 90.0;
        SIA_CHECK(results, grades.update(updated));
        SIA_CHECK(results, grades.findById(gradeId, updated));
        SIA_CHECK(results, updated.nilaiAngka == 90.0);

        db.backupTo(backupPath);
        SIA_CHECK(results, students.remove(studentId));
        SIA_CHECK(results, grades.findAll().empty());

        db.restoreFrom(backupPath);
        SIA_CHECK(results, students.findByNim("20239999", found));
        SIA_CHECK(results, grades.findAll().size() == 1);
        SIA_CHECK(results, db.integrityCheck() == "ok");

        SIA_CHECK(results, grades.remove(gradeId));
        SIA_CHECK(results, courses.remove(courseId));
        SIA_CHECK(results, students.remove(studentId));

        // Validasi nilai di level service: double diperiksa langsung, bukan hasil to_string.
        AcademicService service(db);
        const long long serviceStudentId =
            service.addStudent("20238888", "Uji Nilai", "L", "", "Informatika");
        const long long serviceCourseId =
            service.addCourse("IF888", "Mata Kuliah Nilai", 3, 5);
        SIA_CHECK(results, serviceStudentId > 0);
        SIA_CHECK(results, serviceCourseId > 0);

        SIA_CHECK(results, service.addGrade("20238888", "IF888", 0.0, "2020/2021") > 0);
        SIA_CHECK(results, service.addGrade("20238888", "IF888", 100.0, "2021/2022") > 0);
        SIA_CHECK(results, service.addGrade("20238888", "IF888", 87.5, "2022/2023") > 0);

        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888", 100.0000001));
        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888", -0.0000001));
        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888", 101.0));
        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888", -1.0));
        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888",
                                                    std::numeric_limits<double>::quiet_NaN()));
        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888",
                                                    std::numeric_limits<double>::infinity()));
        SIA_CHECK(results, addGradeThrowsValidation(service, "20238888", "IF888",
                                                    -std::numeric_limits<double>::infinity()));
    }

    removeDatabaseFiles(dbPath);
    removeDatabaseFiles(backupPath);
    return results.summary("test_db");
}
