#include "repository/GradeRepository.hpp"

#include <sqlite3.h>

namespace sia {
namespace repository {

namespace {

const char* const kSelectGrade =
    "SELECT id, mahasiswa_id, mata_kuliah_id, nilai_angka, tahun_akademik FROM nilai";

const char* const kSelectDetail =
    "SELECT n.id, n.mahasiswa_id, m.nim, m.nama, n.mata_kuliah_id, k.kode, k.nama, "
    "n.nilai_angka, n.tahun_akademik "
    "FROM nilai n "
    "JOIN mahasiswa m ON m.id = n.mahasiswa_id "
    "JOIN mata_kuliah k ON k.id = n.mata_kuliah_id";

}  // namespace

GradeRepository::GradeRepository(db::Database& db) : db_(db) {}

models::Grade GradeRepository::fromRow(db::Statement& stmt) {
    models::Grade grade;
    grade.id = stmt.columnInt64(0);
    grade.mahasiswaId = stmt.columnInt64(1);
    grade.mataKuliahId = stmt.columnInt64(2);
    grade.nilaiAngka = stmt.columnDouble(3);
    grade.tahunAkademik = stmt.columnText(4);
    return grade;
}

models::GradeDetail GradeRepository::fromDetailRow(db::Statement& stmt) {
    models::GradeDetail detail;
    detail.gradeId = stmt.columnInt64(0);
    detail.mahasiswaId = stmt.columnInt64(1);
    detail.nim = stmt.columnText(2);
    detail.namaMahasiswa = stmt.columnText(3);
    detail.mataKuliahId = stmt.columnInt64(4);
    detail.kodeMataKuliah = stmt.columnText(5);
    detail.namaMataKuliah = stmt.columnText(6);
    detail.nilaiAngka = stmt.columnDouble(7);
    detail.tahunAkademik = stmt.columnText(8);
    return detail;
}

long long GradeRepository::insert(const models::Grade& grade) {
    const std::string sql =
        "INSERT INTO nilai (mahasiswa_id, mata_kuliah_id, nilai_angka, tahun_akademik) "
        "VALUES (?, ?, ?, ?);";
    db::Statement stmt(db_, sql);
    stmt.bindInt64(1, grade.mahasiswaId);
    stmt.bindInt64(2, grade.mataKuliahId);
    stmt.bindDouble(3, grade.nilaiAngka);
    stmt.bindText(4, grade.tahunAkademik);
    stmt.execute();
    return static_cast<long long>(sqlite3_last_insert_rowid(db_.raw()));
}

bool GradeRepository::update(const models::Grade& grade) {
    const std::string sql =
        "UPDATE nilai SET mahasiswa_id=?, mata_kuliah_id=?, nilai_angka=?, "
        "tahun_akademik=?, updated_at=datetime('now') WHERE id=?;";
    db::Statement stmt(db_, sql);
    stmt.bindInt64(1, grade.mahasiswaId);
    stmt.bindInt64(2, grade.mataKuliahId);
    stmt.bindDouble(3, grade.nilaiAngka);
    stmt.bindText(4, grade.tahunAkademik);
    stmt.bindInt64(5, grade.id);
    stmt.execute();
    return sqlite3_changes(db_.raw()) > 0;
}

bool GradeRepository::remove(long long id) {
    db::Statement stmt(db_, "DELETE FROM nilai WHERE id=?;");
    stmt.bindInt64(1, id);
    stmt.execute();
    return sqlite3_changes(db_.raw()) > 0;
}

std::vector<models::Grade> GradeRepository::findAll() const {
    db::Statement stmt(db_, std::string(kSelectGrade) + " ORDER BY id;");
    std::vector<models::Grade> result;
    while (stmt.step()) {
        result.push_back(fromRow(stmt));
    }
    return result;
}

bool GradeRepository::findById(long long id, models::Grade& out) const {
    db::Statement stmt(db_, std::string(kSelectGrade) + " WHERE id=?;");
    stmt.bindInt64(1, id);
    if (!stmt.step()) {
        return false;
    }
    out = fromRow(stmt);
    return true;
}

std::vector<models::Grade> GradeRepository::findByMahasiswaId(long long mahasiswaId) const {
    db::Statement stmt(db_, std::string(kSelectGrade) + " WHERE mahasiswa_id=? ORDER BY id;");
    stmt.bindInt64(1, mahasiswaId);
    std::vector<models::Grade> result;
    while (stmt.step()) {
        result.push_back(fromRow(stmt));
    }
    return result;
}

std::vector<models::Grade> GradeRepository::findByMataKuliahId(long long mataKuliahId) const {
    db::Statement stmt(db_, std::string(kSelectGrade) + " WHERE mata_kuliah_id=? ORDER BY id;");
    stmt.bindInt64(1, mataKuliahId);
    std::vector<models::Grade> result;
    while (stmt.step()) {
        result.push_back(fromRow(stmt));
    }
    return result;
}

std::vector<models::GradeDetail> GradeRepository::findAllDetails() const {
    db::Statement stmt(db_, std::string(kSelectDetail) + " ORDER BY m.nim, k.kode;");
    std::vector<models::GradeDetail> result;
    while (stmt.step()) {
        result.push_back(fromDetailRow(stmt));
    }
    return result;
}

}  // namespace repository
}  // namespace sia
