#include <cstddef>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "db/Database.hpp"
#include "models/Course.hpp"
#include "models/Grade.hpp"
#include "models/Student.hpp"
#include "service/AcademicService.hpp"
#include "util/InputValidator.hpp"

namespace {

using sia::db::Database;
using sia::db::DbError;
using sia::models::Course;
using sia::models::GradeDetail;
using sia::models::Student;
using sia::service::AcademicService;
using sia::util::InputValidator;
using sia::util::ValidationError;

std::string prompt(const std::string& label) {
    std::cout << label << ": ";
    std::string value;
    std::getline(std::cin, value);
    return value;
}

long long readIdArg(std::istringstream& args, const std::string& label) {
    std::string token;
    if (!(args >> token)) {
        token = prompt(label);
    }
    return InputValidator::id(token, label);
}

void ensureNoExtra(std::istringstream& args) {
    std::string extra;
    if (args >> extra) {
        throw ValidationError("Argumen tambahan tidak dikenal: " + extra);
    }
}

void printHelp() {
    std::cout << "\nPerintah tersedia:\n"
              << "  help                                  tampilkan bantuan\n"
              << "  mahasiswa tambah                      tambah mahasiswa\n"
              << "  mahasiswa ubah <id>                   ubah mahasiswa\n"
              << "  mahasiswa hapus <id>                  hapus mahasiswa\n"
              << "  mahasiswa lihat [nim|nama] [algo]     daftar mahasiswa\n"
              << "  mahasiswa cari <nim> [linear|binary]  cari mahasiswa\n"
              << "  matakuliah tambah|ubah|hapus|lihat    kelola mata kuliah\n"
              << "  nilai tambah|ubah|hapus|lihat [algo]  kelola nilai\n"
              << "  analitik rata|distribusi|ranking|mk   lihat analitik\n"
              << "  backup <file>                         cadangkan database\n"
              << "  restore <file>                        pulihkan dari backup\n"
              << "  seed                                  muat data contoh\n"
              << "  schema                                jalankan schema.sql\n"
              << "  keluar                                tutup aplikasi\n"
              << "Algoritma: bubble | selection | merge\n";
}

void printStudents(const std::vector<Student>& students) {
    if (students.empty()) {
        std::cout << "Tidak ada mahasiswa.\n";
        return;
    }
    std::cout << "ID | NIM | Nama | JK | Tanggal lahir | Program studi\n";
    for (std::size_t i = 0; i < students.size(); ++i) {
        const Student& s = students[i];
        std::cout << s.id << " | " << s.nim << " | " << s.nama << " | " << s.jenisKelamin
                  << " | " << (s.tanggalLahir.empty() ? "-" : s.tanggalLahir) << " | "
                  << s.programStudi << "\n";
    }
}

void printCourses(const std::vector<Course>& courses) {
    if (courses.empty()) {
        std::cout << "Tidak ada mata kuliah.\n";
        return;
    }
    std::cout << "ID | Kode | Nama | SKS | Semester\n";
    for (std::size_t i = 0; i < courses.size(); ++i) {
        const Course& c = courses[i];
        std::cout << c.id << " | " << c.kode << " | " << c.nama << " | " << c.sks << " | "
                  << c.semester << "\n";
    }
}

void printGradeDetails(const std::vector<GradeDetail>& details) {
    if (details.empty()) {
        std::cout << "Tidak ada nilai.\n";
        return;
    }
    std::cout << "NIM | Mahasiswa | Kode MK | Mata kuliah | Nilai | Predikat | Tahun\n";
    for (std::size_t i = 0; i < details.size(); ++i) {
        const GradeDetail& d = details[i];
        std::cout << d.nim << " | " << d.namaMahasiswa << " | " << d.kodeMataKuliah << " | "
                  << d.namaMataKuliah << " | " << d.nilaiAngka << " | "
                  << sia::models::predikatFromNilai(d.nilaiAngka) << " | " << d.tahunAkademik
                  << "\n";
    }
}

void handleMahasiswa(AcademicService& service, std::istringstream& args) {
    std::string action;
    args >> action;
    if (action == "tambah") {
        ensureNoExtra(args);
        const std::string nim = prompt("NIM");
        const std::string nama = prompt("Nama");
        const std::string jk = prompt("Jenis kelamin (L/P)");
        const std::string lahir = prompt("Tanggal lahir (YYYY-MM-DD, kosongkan jika tidak ada)");
        const std::string prodi = prompt("Program studi");
        const long long id = service.addStudent(nim, nama, jk, lahir, prodi);
        std::cout << "Mahasiswa ditambahkan dengan id " << id << "\n";
    } else if (action == "ubah") {
        const long long id = readIdArg(args, "ID mahasiswa");
        ensureNoExtra(args);
        const std::string nim = prompt("NIM");
        const std::string nama = prompt("Nama");
        const std::string jk = prompt("Jenis kelamin (L/P)");
        const std::string lahir = prompt("Tanggal lahir (YYYY-MM-DD)");
        const std::string prodi = prompt("Program studi");
        if (service.updateStudent(id, nim, nama, jk, lahir, prodi)) {
            std::cout << "Mahasiswa diperbarui.\n";
        } else {
            std::cout << "ID tidak ditemukan.\n";
        }
    } else if (action == "hapus") {
        const long long id = readIdArg(args, "ID mahasiswa");
        ensureNoExtra(args);
        std::cout << (service.removeStudent(id) ? "Mahasiswa dihapus.\n"
                                                : "ID tidak ditemukan.\n");
    } else if (action == "lihat") {
        std::string sortBy = "nim";
        std::string algorithm = "merge";
        args >> sortBy >> algorithm;
        ensureNoExtra(args);
        printStudents(service.listStudents(sortBy, algorithm));
    } else if (action == "cari") {
        std::string nim;
        args >> nim;
        if (nim.empty()) {
            nim = prompt("NIM yang dicari");
        }
        std::string mode = "linear";
        args >> mode;
        const bool useBinary = InputValidator::searchMode(mode, "Mode pencarian");
        ensureNoExtra(args);
        Student found;
        if (service.findStudentByNim(nim, useBinary, found)) {
            printStudents(std::vector<Student>(1, found));
        } else {
            std::cout << "Mahasiswa tidak ditemukan.\n";
        }
    } else {
        std::cout << "Aksi tidak dikenal. Ketik 'help'.\n";
    }
}

void handleMatakuliah(AcademicService& service, std::istringstream& args) {
    std::string action;
    args >> action;
    if (action == "tambah" || action == "ubah") {
        long long id = 0;
        if (action == "ubah") {
            id = readIdArg(args, "ID mata kuliah");
        }
        ensureNoExtra(args);
        const std::string kode = prompt("Kode");
        const std::string nama = prompt("Nama");
        const int sks = sia::util::InputValidator::integer(prompt("SKS (1-6)"), 1, 6, "SKS");
        const int semester =
            sia::util::InputValidator::integer(prompt("Semester (1-8)"), 1, 8, "Semester");
        if (action == "tambah") {
            std::cout << "Mata kuliah ditambahkan dengan id "
                      << service.addCourse(kode, nama, sks, semester) << "\n";
        } else {
            std::cout << (service.updateCourse(id, kode, nama, sks, semester)
                              ? "Mata kuliah diperbarui.\n"
                              : "ID tidak ditemukan.\n");
        }
    } else if (action == "hapus") {
        const long long id = readIdArg(args, "ID mata kuliah");
        ensureNoExtra(args);
        std::cout << (service.removeCourse(id) ? "Mata kuliah dihapus.\n" : "ID tidak ditemukan.\n");
    } else if (action == "lihat") {
        ensureNoExtra(args);
        printCourses(service.listCourses());
    } else {
        std::cout << "Aksi tidak dikenal. Ketik 'help'.\n";
    }
}

void handleNilai(AcademicService& service, std::istringstream& args) {
    std::string action;
    args >> action;
    if (action == "tambah" || action == "ubah") {
        long long id = 0;
        if (action == "ubah") {
            id = readIdArg(args, "ID nilai");
        }
        ensureNoExtra(args);
        const std::string nim = prompt("NIM mahasiswa");
        const std::string kode = prompt("Kode mata kuliah");
        const double angka = sia::util::InputValidator::real(prompt("Nilai (0-100)"), 0.0, 100.0,
                                                             "Nilai");
        const std::string tahun =
            sia::util::InputValidator::tahunAkademik(prompt("Tahun akademik (YYYY/YYYY)"),
                                                     "Tahun akademik");
        if (action == "tambah") {
            std::cout << "Nilai ditambahkan dengan id "
                      << service.addGrade(nim, kode, angka, tahun) << "\n";
        } else {
            std::cout << (service.updateGrade(id, nim, kode, angka, tahun)
                              ? "Nilai diperbarui.\n"
                              : "ID tidak ditemukan.\n");
        }
    } else if (action == "hapus") {
        const long long id = readIdArg(args, "ID nilai");
        ensureNoExtra(args);
        std::cout << (service.removeGrade(id) ? "Nilai dihapus.\n" : "ID tidak ditemukan.\n");
    } else if (action == "lihat") {
        std::string algorithm = "merge";
        args >> algorithm;
        ensureNoExtra(args);
        printGradeDetails(service.listGradeDetails(algorithm));
    } else {
        std::cout << "Aksi tidak dikenal. Ketik 'help'.\n";
    }
}

void handleAnalitik(AcademicService& service, std::istringstream& args) {
    std::string action;
    args >> action;
    ensureNoExtra(args);
    if (action == "rata") {
        std::cout << "Rata-rata seluruh nilai: " << service.overallAverage() << "\n";
    } else if (action == "distribusi") {
        const sia::analytics::Distribution d = service.distribution();
        std::cout << "A: " << d.a << " | B: " << d.b << " | C: " << d.c << " | D: " << d.d
                  << " | E: " << d.e << " | total: " << d.total() << "\n";
    } else if (action == "ranking") {
        const std::vector<sia::analytics::RankEntry> ranks = service.ranking();
        if (ranks.empty()) {
            std::cout << "Tidak ada nilai untuk diranking.\n";
            return;
        }
        std::cout << "Peringkat | NIM | Nama | Rata-rata\n";
        for (std::size_t i = 0; i < ranks.size(); ++i) {
            std::cout << ranks[i].peringkat << " | " << ranks[i].nim << " | " << ranks[i].nama
                      << " | " << ranks[i].average << "\n";
        }
    } else if (action == "mk") {
        const std::vector<sia::analytics::CourseAverage> averages = service.courseAverages();
        std::cout << "Kode | Mata kuliah | Rata-rata | Jumlah nilai\n";
        for (std::size_t i = 0; i < averages.size(); ++i) {
            std::cout << averages[i].kode << " | " << averages[i].nama << " | "
                      << averages[i].average << " | " << averages[i].jumlahNilai << "\n";
        }
    } else {
        std::cout << "Aksi tidak dikenal. Ketik 'help'.\n";
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    const std::string dbPath = argc > 1 ? argv[1] : "sia.db";
    try {
        Database db(dbPath);
        db.executeScriptFile("sql/schema.sql");
        AcademicService service(db);
        std::cout << "SIA siap. Database: " << dbPath << "\n";
        std::cout << "Ketik 'help' untuk daftar perintah.\n";

        while (true) {
            std::cout << "\nsia> ";
            std::string line;
            if (!std::getline(std::cin, line)) {
                break;
            }
            std::istringstream args(line);
            std::string command;
            args >> command;
            try {
                if (command.empty()) {
                    continue;
                } else if (command == "keluar" || command == "exit") {
                    break;
                } else if (command == "help") {
                    ensureNoExtra(args);
                    printHelp();
                } else if (command == "mahasiswa") {
                    handleMahasiswa(service, args);
                } else if (command == "matakuliah") {
                    handleMatakuliah(service, args);
                } else if (command == "nilai") {
                    handleNilai(service, args);
                } else if (command == "analitik") {
                    handleAnalitik(service, args);
                } else if (command == "backup") {
                    std::string destination;
                    args >> destination;
                    if (destination.empty()) {
                        destination = prompt("File tujuan backup");
                    }
                    ensureNoExtra(args);
                    service.backup(destination);
                    std::cout << "Backup dibuat: " << destination << "\n";
                } else if (command == "restore") {
                    std::string source;
                    args >> source;
                    if (source.empty()) {
                        source = prompt("File backup");
                    }
                    ensureNoExtra(args);
                    service.restore(source);
                    std::cout << "Database dipulihkan dari: " << source << "\n";
                } else if (command == "seed") {
                    ensureNoExtra(args);
                    db.executeScriptFile("sql/seed.sql");
                    std::cout << "Data contoh dimuat.\n";
                } else if (command == "schema") {
                    ensureNoExtra(args);
                    db.executeScriptFile("sql/schema.sql");
                    std::cout << "Schema diterapkan.\n";
                } else {
                    std::cout << "Perintah tidak dikenal: " << command << "\n";
                }
            } catch (const ValidationError& error) {
                std::cout << "Validasi gagal: " << error.what() << "\n";
            } catch (const DbError& error) {
                std::cout << "Database error (" << error.code() << "): " << error.what() << "\n";
            } catch (const std::exception& error) {
                std::cout << "Error: " << error.what() << "\n";
            }
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Fatal: " << error.what() << "\n";
        return 1;
    }
}
