#include "repository/CourseRepository.hpp"

#include <sqlite3.h>

namespace sia {
namespace repository {

CourseRepository::CourseRepository(db::Database& db) : db_(db) {}

models::Course CourseRepository::fromRow(db::Statement& stmt) {
    models::Course course;
    course.id = stmt.columnInt64(0);
    course.kode = stmt.columnText(1);
    course.nama = stmt.columnText(2);
    course.sks = stmt.columnInt(3);
    course.semester = stmt.columnInt(4);
    return course;
}

long long CourseRepository::insert(const models::Course& course) {
    const std::string sql =
        "INSERT INTO mata_kuliah (kode, nama, sks, semester) VALUES (?, ?, ?, ?);";
    db::Statement stmt(db_, sql);
    stmt.bindText(1, course.kode);
    stmt.bindText(2, course.nama);
    stmt.bindInt(3, course.sks);
    stmt.bindInt(4, course.semester);
    stmt.execute();
    return static_cast<long long>(sqlite3_last_insert_rowid(db_.raw()));
}

bool CourseRepository::update(const models::Course& course) {
    const std::string sql =
        "UPDATE mata_kuliah SET kode=?, nama=?, sks=?, semester=?, "
        "updated_at=datetime('now') WHERE id=?;";
    db::Statement stmt(db_, sql);
    stmt.bindText(1, course.kode);
    stmt.bindText(2, course.nama);
    stmt.bindInt(3, course.sks);
    stmt.bindInt(4, course.semester);
    stmt.bindInt64(5, course.id);
    stmt.execute();
    return sqlite3_changes(db_.raw()) > 0;
}

bool CourseRepository::remove(long long id) {
    db::Statement stmt(db_, "DELETE FROM mata_kuliah WHERE id=?;");
    stmt.bindInt64(1, id);
    stmt.execute();
    return sqlite3_changes(db_.raw()) > 0;
}

std::vector<models::Course> CourseRepository::findAll() const {
    const std::string sql =
        "SELECT id, kode, nama, sks, semester FROM mata_kuliah ORDER BY kode;";
    db::Statement stmt(db_, sql);
    std::vector<models::Course> result;
    while (stmt.step()) {
        result.push_back(fromRow(stmt));
    }
    return result;
}

bool CourseRepository::findById(long long id, models::Course& out) const {
    const std::string sql =
        "SELECT id, kode, nama, sks, semester FROM mata_kuliah WHERE id=?;";
    db::Statement stmt(db_, sql);
    stmt.bindInt64(1, id);
    if (!stmt.step()) {
        return false;
    }
    out = fromRow(stmt);
    return true;
}

bool CourseRepository::findByKode(const std::string& kode, models::Course& out) const {
    const std::string sql =
        "SELECT id, kode, nama, sks, semester FROM mata_kuliah WHERE kode=?;";
    db::Statement stmt(db_, sql);
    stmt.bindText(1, kode);
    if (!stmt.step()) {
        return false;
    }
    out = fromRow(stmt);
    return true;
}

}  // namespace repository
}  // namespace sia
