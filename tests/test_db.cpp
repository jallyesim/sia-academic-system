#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "db/Database.hpp"
#include "db/Transaction.hpp"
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
using sia::db::Transaction;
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

bool fileExistsPlain(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    return file.good();
}

#ifdef _WIN32
// TDM-GCC 4.9.2 tidak mendeklarasikan CreateSymbolicLinkA; ambil lewat
// GetProcAddress dan skip bila API tidak tersedia.
bool createSymbolicLinkAt(const std::string& alias, const std::string& target) {
    typedef BOOL (WINAPI *CreateSymbolicLinkFn)(LPCSTR, LPCSTR, DWORD);
    HMODULE kernel32 = GetModuleHandleA("kernel32.dll");
    if (kernel32 == nullptr) {
        return false;
    }
    CreateSymbolicLinkFn createSymbolicLink =
        reinterpret_cast<CreateSymbolicLinkFn>(
            GetProcAddress(kernel32, "CreateSymbolicLinkA"));
    if (createSymbolicLink == nullptr) {
        return false;
    }
    return createSymbolicLink(alias.c_str(), target.c_str(), 0) != 0;
}
#else
bool createSymbolicLinkAt(const std::string& alias, const std::string& target) {
    return ::symlink(target.c_str(), alias.c_str()) == 0;
}
#endif

// Membuat hard link (POSIX) atau symlink (Windows). Mengembalikan false bila
// fasilitas tidak tersedia, sehingga test dapat di-skip secara eksplisit.
bool createAlias(const std::string& target, const std::string& alias) {
#ifdef _WIN32
    return createSymbolicLinkAt(alias, target);
#else
    return ::link(target.c_str(), alias.c_str()) == 0;
#endif
}

bool createSymbolicLinkToMissing(const std::string& alias, const std::string& target) {
    return createSymbolicLinkAt(alias, target);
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

        // F3: menimpa database aktif dengan backup/restore harus ditolak.
        bool samePathBackupRejected = false;
        try {
            db.backupTo(db.path());
        } catch (const DbError&) {
            samePathBackupRejected = true;
        }
        SIA_CHECK(results, samePathBackupRejected);

        bool samePathRestoreRejected = false;
        try {
            db.restoreFrom(db.path());
        } catch (const DbError&) {
            samePathRestoreRejected = true;
        }
        SIA_CHECK(results, samePathRestoreRejected);

        // F3: guard harus mengembalikan kode SQLite_MISUSE (bukan DbError umum)
        // dan database tetap utuh setelah penolakan.
        int samePathCode = 0;
        try {
            db.backupTo(db.path());
        } catch (const DbError& error) {
            samePathCode = error.code();
        }
        SIA_CHECK(results, samePathCode == SQLITE_MISUSE);
        SIA_CHECK(results, db.integrityCheck() == "ok");

        // F3: fail-closed untuk sumber yang tidak bisa diverifikasi/dibaca.
        bool missingSourceRejected = false;
        try {
            db.restoreFrom("build/tidak_ada_sama_sekali.db");
        } catch (const DbError&) {
            missingSourceRejected = true;
        }
        SIA_CHECK(results, missingSourceRejected);
        SIA_CHECK(results, db.integrityCheck() == "ok");

        // F3: backup ke file baru yang belum ada harus didukung (candidate
        // tidak ada -> verifikasi induk + nama, bukan Unknown/Different mentah).
        const std::string freshBackupPath = "build/test_backup_baru.db";
        removeDatabaseFiles(freshBackupPath);
        bool freshBackupOk = true;
        try {
            db.backupTo(freshBackupPath);
        } catch (const DbError&) {
            freshBackupOk = false;
        }
        SIA_CHECK(results, freshBackupOk);
        SIA_CHECK(results, fileExistsPlain(freshBackupPath));

        // F3: kandidat berupa symlink rusak tidak boleh dibaca sebagai "file baru".
        // Guard publik hanya mengekspos DbError, jadi yang diverifikasi adalah
        // operasi ditolak dan database tetap utuh — bukan Unknown terisolasi.
        const std::string brokenLinkPath = "build/test_backup_symlink_rusak.db";
        std::remove(brokenLinkPath.c_str());
        const bool brokenLinkCreated =
            createSymbolicLinkToMissing(brokenLinkPath, "build/target_tidak_ada.db");
        if (!brokenLinkCreated) {
            std::cout << "SKIP test_db: pembuatan symlink rusak tidak tersedia\n";
        } else {
            bool brokenLinkRejected = false;
            try {
                db.backupTo(brokenLinkPath);
            } catch (const DbError&) {
                brokenLinkRejected = true;
            }
            SIA_CHECK(results, brokenLinkRejected);
            SIA_CHECK(results, db.integrityCheck() == "ok");
            std::remove(brokenLinkPath.c_str());
        }

        // F3: Different untuk file yang sudah ada (bukan database aktif).
        bool existingTargetOk = true;
        try {
            db.backupTo(backupPath);
        } catch (const DbError&) {
            existingTargetOk = false;
        }
        SIA_CHECK(results, existingTargetOk);

        // F3: Same melalui hard link (POSIX) atau symlink (Windows), dengan
        // skip eksplisit bila pembuatan link tidak tersedia.
        const std::string aliasPath = "build/test_db_alias_link";
        std::remove(aliasPath.c_str());
        const bool aliasCreated = createAlias(dbPath, aliasPath);
        if (!aliasCreated) {
            std::cout << "SKIP test_db: pembuatan hard link/symlink tidak tersedia\n";
        } else {
            bool aliasBackupRejected = false;
            try {
                db.backupTo(aliasPath);
            } catch (const DbError& error) {
                aliasBackupRejected = error.code() == SQLITE_MISUSE;
            }
            SIA_CHECK(results, aliasBackupRejected);
            std::remove(aliasPath.c_str());
        }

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

        // F6: field mahasiswa disimpan dalam bentuk trim dan dapat dicari.
        const long long trimmedStudentId =
            service.addStudent("  20238889  ", "  Nama Trim  ", "P", "", "  Informatika  ");
        SIA_CHECK(results, trimmedStudentId > 0);
        Student trimmedFound;
        SIA_CHECK(results, service.findStudentByNim("20238889", true, trimmedFound));
        SIA_CHECK(results, trimmedFound.nim == "20238889");
        SIA_CHECK(results, trimmedFound.nama == "Nama Trim");
        SIA_CHECK(results, trimmedFound.programStudi == "Informatika");

        // F6: nilai dengan NIM/kode ber-spasi tetap menemukan data yang tersimpan trim.
        SIA_CHECK(results,
                  service.addGrade("  20238889  ", "  IF888  ", 75.0, "2023/2024") > 0);

        // W7: update()/remove() pada ID tidak ada harus mengembalikan false.
        Course missingCourse;
        missingCourse.id = 987654321;
        missingCourse.kode = "IF000";
        missingCourse.nama = "Tidak ada";
        missingCourse.sks = 1;
        missingCourse.semester = 1;
        SIA_CHECK(results, !courses.update(missingCourse));
        SIA_CHECK(results, !courses.remove(987654321));
        SIA_CHECK(results, !grades.remove(987654321));
        // F10: executeScriptFile harus me-rollback seluruh script saat SQL gagal.
        const std::string rollbackScriptPath =
            "build/test_execute_script_rollback.sql";

        {
            std::ofstream script(rollbackScriptPath.c_str(),
                                 std::ios::out | std::ios::trunc);
            script
                << "BEGIN TRANSACTION;\n"
                << "INSERT INTO mahasiswa "
                << "(nim, nama, jenis_kelamin, program_studi) "
                << "VALUES ('20999991', 'Rollback Script', "
                << "'L', 'Informatika');\n"
                << "INVALID SQL STATEMENT;\n";
            script.close();
            SIA_CHECK(results, !script.fail());
        }

        bool scriptFailureRejected = false;
        try {
            db.executeScriptFile(rollbackScriptPath);
        } catch (const DbError&) {
            scriptFailureRejected = true;
        }

        Student rollbackScriptStudent;
        SIA_CHECK(results, scriptFailureRejected);
        SIA_CHECK(results,
                  !students.findByNim("20999991", rollbackScriptStudent));
        SIA_CHECK(results, db.integrityCheck() == "ok");

        std::remove(rollbackScriptPath.c_str());

        // W7: transaksi commit dan rollback.
        {
            Transaction committed(db);
            SIA_CHECK(results, committed.active());
            Student txStudent;
            txStudent.nim = "20238890";
            txStudent.nama = "Transaksi";
            txStudent.jenisKelamin = "L";
            txStudent.programStudi = "Informatika";
            SIA_CHECK(results, students.insert(txStudent) > 0);
            committed.commit();
            SIA_CHECK(results, !committed.active());
        }
        SIA_CHECK(results, students.findByNim("20238890", found));

        {
            Transaction rolledBack(db);
            Student txStudent;
            txStudent.nim = "20238891";
            txStudent.nama = "Rollback";
            txStudent.jenisKelamin = "P";
            txStudent.programStudi = "Informatika";
            SIA_CHECK(results, students.insert(txStudent) > 0);
            rolledBack.rollback();
            SIA_CHECK(results, !rolledBack.active());
        }
        SIA_CHECK(results, !students.findByNim("20238891", found));

        // W7: restore dari file yang tidak ada harus gagal sebelum menimpa DB.
        bool missingBackupRejected = false;
        try {
            db.restoreFrom("build/tidak_ada.db");
        } catch (const DbError&) {
            missingBackupRejected = true;
        }
        SIA_CHECK(results, missingBackupRejected);
        SIA_CHECK(results, db.integrityCheck() == "ok");
    }

    removeDatabaseFiles(dbPath);
    removeDatabaseFiles(backupPath);
    return results.summary("test_db");
}
