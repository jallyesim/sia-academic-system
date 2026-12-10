#include "db/Statement.hpp"

#include <sqlite3.h>

#include <string>

namespace sia {
namespace db {

Statement::Statement(Database& db, const std::string& sql) : stmt_(nullptr) {
    int rc = sqlite3_prepare_v2(db.raw(), sql.c_str(), -1, &stmt_, nullptr);
    if (rc != SQLITE_OK) {
        throw DbError("Gagal menyiapkan query: " + std::string(sqlite3_errmsg(db.raw())) +
                          " | SQL: " + sql,
                      rc);
    }
}

Statement::~Statement() {
    if (stmt_ != nullptr) {
        sqlite3_finalize(stmt_);
        stmt_ = nullptr;
    }
}

void Statement::checkBind(int rc, int index) const {
    if (rc != SQLITE_OK) {
        throw DbError("Gagal mengikat parameter ke-" + std::to_string(index), rc);
    }
}

void Statement::checkStep(int rc) const {
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) {
        sqlite3* db = sqlite3_db_handle(stmt_);
        std::string msg = db == nullptr ? sqlite3_errstr(rc) : sqlite3_errmsg(db);
        throw DbError("Gagal mengeksekusi statement: " + msg, rc);
    }
}

void Statement::bindInt(int index, int value) {
    checkBind(sqlite3_bind_int(stmt_, index, value), index);
}

void Statement::bindInt64(int index, long long value) {
    checkBind(sqlite3_bind_int64(stmt_, index, static_cast<sqlite3_int64>(value)), index);
}

void Statement::bindDouble(int index, double value) {
    checkBind(sqlite3_bind_double(stmt_, index, value), index);
}

void Statement::bindText(int index, const std::string& value) {
    checkBind(sqlite3_bind_text(stmt_, index, value.c_str(), -1, SQLITE_TRANSIENT), index);
}

void Statement::bindNull(int index) {
    checkBind(sqlite3_bind_null(stmt_, index), index);
}

bool Statement::step() {
    int rc = sqlite3_step(stmt_);
    checkStep(rc);
    return rc == SQLITE_ROW;
}

void Statement::execute() {
    while (step()) {
        // Baris hasil SELECT dibaca oleh pemanggil; untuk DML tidak ada baris.
    }
}

void Statement::reset() {
    int rc = sqlite3_reset(stmt_);
    sqlite3_clear_bindings(stmt_);
    if (rc != SQLITE_OK) {
        checkStep(rc);
    }
}

int Statement::columnInt(int index) const {
    return sqlite3_column_int(stmt_, index);
}

long long Statement::columnInt64(int index) const {
    return static_cast<long long>(sqlite3_column_int64(stmt_, index));
}

double Statement::columnDouble(int index) const {
    return sqlite3_column_double(stmt_, index);
}

std::string Statement::columnText(int index) const {
    const unsigned char* text = sqlite3_column_text(stmt_, index);
    if (text == nullptr) {
        return std::string();
    }
    return reinterpret_cast<const char*>(text);
}

bool Statement::columnIsNull(int index) const {
    return sqlite3_column_type(stmt_, index) == SQLITE_NULL;
}

}  // namespace db
}  // namespace sia
