#include "repository/StudentRepository.hpp"

#include <sqlite3.h>

namespace sia {
namespace repository {

StudentRepository::StudentRepository(db::Database& db) : db_(db) {}

models::Student StudentRepository::fromRow(db::Statement& stmt) {
    models::Student student;
    student.id = stmt.columnInt64(0);
    student.nim = stmt.columnText(1);
    student.nama = stmt.columnText(2);
    student.jenisKelamin = stmt.columnText(3);
    student.tanggalLahir = stmt.columnText(4);
    student.programStudi = stmt.columnText(5);
    return student;
}

long long StudentRepository::insert(const models::Student& student) {
    const std::string sql =
        "INSERT INTO mahasiswa (nim, nama, jenis_kelamin, tanggal_lahir, program_studi) "
        "VALUES (?, ?, ?, ?, ?);";
    db::Statement stmt(db_, sql);
    stmt.bindText(1, student.nim);
    stmt.bindText(2, student.nama);
    stmt.bindText(3, student.jenisKelamin);
    if (student.tanggalLahir.empty()) {
        stmt.bindNull(4);
    } else {
        stmt.bindText(4, student.tanggalLahir);
    }
    stmt.bindText(5, student.programStudi);
    stmt.execute();
    return static_cast<long long>(sqlite3_last_insert_rowid(db_.raw()));
}

bool StudentRepository::update(const models::Student& student) {
    const std::string sql =
        "UPDATE mahasiswa SET nim=?, nama=?, jenis_kelamin=?, tanggal_lahir=?, "
        "program_studi=?, updated_at=datetime('now') WHERE id=?;";
    db::Statement stmt(db_, sql);
    stmt.bindText(1, student.nim);
    stmt.bindText(2, student.nama);
    stmt.bindText(3, student.jenisKelamin);
    if (student.tanggalLahir.empty()) {
        stmt.bindNull(4);
    } else {
        stmt.bindText(4, student.tanggalLahir);
    }
    stmt.bindText(5, student.programStudi);
    stmt.bindInt64(6, student.id);
    stmt.execute();
    return sqlite3_changes(db_.raw()) > 0;
}

bool StudentRepository::remove(long long id) {
    db::Statement stmt(db_, "DELETE FROM mahasiswa WHERE id=?;");
    stmt.bindInt64(1, id);
    stmt.execute();
    return sqlite3_changes(db_.raw()) > 0;
}

std::vector<models::Student> StudentRepository::findAll() const {
    const std::string sql =
        "SELECT id, nim, nama, jenis_kelamin, COALESCE(tanggal_lahir, ''), program_studi "
        "FROM mahasiswa ORDER BY nim;";
    db::Statement stmt(db_, sql);
    std::vector<models::Student> result;
    while (stmt.step()) {
        result.push_back(fromRow(stmt));
    }
    return result;
}

bool StudentRepository::findById(long long id, models::Student& out) const {
    const std::string sql =
        "SELECT id, nim, nama, jenis_kelamin, COALESCE(tanggal_lahir, ''), program_studi "
        "FROM mahasiswa WHERE id=?;";
    db::Statement stmt(db_, sql);
    stmt.bindInt64(1, id);
    if (!stmt.step()) {
        return false;
    }
    out = fromRow(stmt);
    return true;
}

bool StudentRepository::findByNim(const std::string& nim, models::Student& out) const {
    const std::string sql =
        "SELECT id, nim, nama, jenis_kelamin, COALESCE(tanggal_lahir, ''), program_studi "
        "FROM mahasiswa WHERE nim=?;";
    db::Statement stmt(db_, sql);
    stmt.bindText(1, nim);
    if (!stmt.step()) {
        return false;
    }
    out = fromRow(stmt);
    return true;
}

}  // namespace repository
}  // namespace sia
