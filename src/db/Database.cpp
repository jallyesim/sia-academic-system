#include "db/Database.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

namespace sia {
namespace db {

namespace {

std::string errorMessage(sqlite3* db, int rc) {
    if (db != nullptr) {
        return sqlite3_errmsg(db);
    }
    return sqlite3_errstr(rc);
}

int errorCode(sqlite3* db, int rc) {
    return db != nullptr ? sqlite3_extended_errcode(db) : rc;
}

bool fileExists(const std::string& path) {
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return false;
    }
    std::fclose(file);
    return true;
}

// Normalisasi separator dan huruf besar/kecil agar path Windows yang sama
// dikenali sebagai file yang sama.
std::string normalizePath(const std::string& path) {
#ifdef _WIN32
    std::string full = path;
    for (std::size_t i = 0; i < full.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(full[i]);
        if (ch == '\\') {
            full[i] = '/';
        } else {
            full[i] = static_cast<char>(std::tolower(ch));
        }
    }
    return full;
#else
    return path;
#endif
}

// Path absolut relatif terhadap working directory saat fungsi dipanggil.
std::string absolutePath(const std::string& path) {
#ifdef _WIN32
    char resolved[4096];
    if (_fullpath(resolved, path.c_str(), sizeof(resolved)) != nullptr) {
        return normalizePath(resolved);
    }
#endif
    return normalizePath(path);
}

// Identitas file database dihitung sekali saat koneksi dibuka. Database tanpa
// file (":memory:" atau path kosong) tidak punya identitas yang bisa dibandingkan.
std::string fileIdentity(const std::string& path) {
    if (path.empty() || path == ":memory:") {
        return std::string();
    }
    return absolutePath(path);
}

// Rollback diam-diam hanya dipakai saat menangani error lain, supaya
// kegagalan rollback tidak menutupi error aslinya.
void rollbackIfActive(sqlite3* db) noexcept {
    if (db == nullptr || sqlite3_get_autocommit(db) != 0) {
        return;
    }
    char* err = nullptr;
    sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, &err);
    sqlite3_free(err);
}

bool rawHasTable(sqlite3* db, const std::string& name) {
    const char* sql = "SELECT 1 FROM sqlite_master WHERE type='table' AND name=? LIMIT 1";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        throw DbError("Gagal memeriksa tabel: " + errorMessage(db, rc), rc);
    }
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    bool found = (rc == SQLITE_ROW);
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) {
        std::string msg = errorMessage(db, rc);
        sqlite3_finalize(stmt);
        throw DbError("Gagal memeriksa tabel: " + msg, rc);
    }
    sqlite3_finalize(stmt);
    return found;
}

std::string rawIntegrityCheck(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db, "PRAGMA integrity_check;", -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        throw DbError("Gagal menjalankan integrity_check: " + errorMessage(db, rc), rc);
    }
    std::vector<std::string> results;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        results.push_back(text == nullptr ? std::string() : reinterpret_cast<const char*>(text));
    }
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        throw DbError("Gagal menjalankan integrity_check: " + errorMessage(db, rc), rc);
    }
    if (results.empty()) {
        return "tidak ada hasil";
    }
    std::ostringstream out;
    for (std::size_t i = 0; i < results.size(); ++i) {
        if (i != 0) {
            out << "; ";
        }
        out << results[i];
    }
    return out.str();
}

sqlite3* openDatabase(const std::string& path, int flags, const std::string& context) {
    sqlite3* db = nullptr;
    int rc = sqlite3_open_v2(path.c_str(), &db, flags, nullptr);
    if (rc != SQLITE_OK) {
        std::string msg = errorMessage(db, rc);
        int code = errorCode(db, rc);
        if (db != nullptr) {
            sqlite3_close(db);
        }
        throw DbError(context + " '" + path + "': " + msg, code);
    }
    return db;
}

}  // namespace

DbError::DbError(const std::string& message, int sqliteCode)
    : std::runtime_error(message), code_(sqliteCode) {}

Database::Database(const std::string& path)
    : db_(openDatabase(path, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, "Gagal membuka database")),
      path_(path),
      pathIdentity_(fileIdentity(path)) {
    applyPragmas();
}

Database::~Database() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

void Database::applyPragmas() {
    execute("PRAGMA foreign_keys = ON;");
    execute("PRAGMA busy_timeout = 5000;");
    execute("PRAGMA journal_mode = WAL;");
}

void Database::ensureOpen() const {
    if (db_ == nullptr) {
        throw DbError("Koneksi database sudah ditutup", SQLITE_MISUSE);
    }
}

void Database::execute(const std::string& sql) {
    ensureOpen();
    char* err = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        std::string msg = err == nullptr ? errorMessage(db_, rc) : err;
        int code = errorCode(db_, rc);
        sqlite3_free(err);
        throw DbError("SQL gagal: " + msg, code);
    }
}

void Database::executeScriptFile(const std::string& path) {
    ensureOpen();
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    if (!file) {
        throw DbError("File SQL tidak ditemukan: " + path, SQLITE_CANTOPEN);
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const bool startedOutsideTransaction = sqlite3_get_autocommit(db_) != 0;
    try {
        execute(buffer.str());
    } catch (...) {
        // Hanya rollback transaksi yang dimulai oleh skrip ini; transaksi
        // milik pemanggil tidak boleh dibatalkan diam-diam.
        if (startedOutsideTransaction) {
            rollbackIfActive(db_);
        }
        throw;
    }
}

bool Database::hasTable(const std::string& name) const {
    ensureOpen();
    return rawHasTable(db_, name);
}

std::string Database::integrityCheck() const {
    ensureOpen();
    return rawIntegrityCheck(db_);
}

void Database::backupTo(const std::string& destination) const {
    ensureOpen();
    if (!pathIdentity_.empty() && absolutePath(destination) == pathIdentity_) {
        throw DbError("Tujuan backup tidak boleh sama dengan database aktif: " + destination,
                      SQLITE_MISUSE);
    }
    sqlite3* dst = openDatabase(destination,
                                SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                                "Gagal membuka file backup");
    sqlite3_backup* backup = sqlite3_backup_init(dst, "main", db_, "main");
    if (backup == nullptr) {
        std::string msg = errorMessage(dst, SQLITE_ERROR);
        int code = errorCode(dst, SQLITE_ERROR);
        sqlite3_close(dst);
        throw DbError("Gagal memulai backup: " + msg, code);
    }
    int stepRc = sqlite3_backup_step(backup, -1);
    int finishRc = sqlite3_backup_finish(backup);
    std::string msg = errorMessage(dst, stepRc);
    sqlite3_close(dst);
    if (stepRc != SQLITE_DONE) {
        throw DbError("Gagal menyalin database: " + msg, stepRc);
    }
    if (finishRc != SQLITE_OK) {
        throw DbError("Gagal menyelesaikan backup", finishRc);
    }
}

void Database::restoreFrom(const std::string& source) {
    ensureOpen();
    if (!pathIdentity_.empty() && absolutePath(source) == pathIdentity_) {
        throw DbError("Sumber restore tidak boleh sama dengan database aktif: " + source,
                      SQLITE_MISUSE);
    }
    if (!fileExists(source)) {
        throw DbError("File backup tidak ditemukan: " + source, SQLITE_CANTOPEN);
    }

    // Validasi sumber sebelum menimpa database yang sedang aktif.
    sqlite3* check = openDatabase(source, SQLITE_OPEN_READONLY, "Gagal membaca file backup");
    try {
        std::string integrity = rawIntegrityCheck(check);
        if (integrity != "ok") {
            throw DbError("File backup rusak: " + integrity, SQLITE_CORRUPT);
        }
        const char* required[] = {"mahasiswa", "mata_kuliah", "nilai"};
        for (std::size_t i = 0; i < 3; ++i) {
            if (!rawHasTable(check, required[i])) {
                throw DbError("File backup tidak memiliki tabel: " + std::string(required[i]),
                              SQLITE_ERROR);
            }
        }
    } catch (...) {
        sqlite3_close(check);
        throw;
    }
    sqlite3_close(check);

    sqlite3* src = openDatabase(source, SQLITE_OPEN_READONLY, "Gagal membaca file backup");
    sqlite3_backup* backup = sqlite3_backup_init(db_, "main", src, "main");
    if (backup == nullptr) {
        std::string msg = errorMessage(src, SQLITE_ERROR);
        int code = errorCode(src, SQLITE_ERROR);
        sqlite3_close(src);
        throw DbError("Gagal memulai restore: " + msg, code);
    }
    int stepRc = sqlite3_backup_step(backup, -1);
    int finishRc = sqlite3_backup_finish(backup);
    std::string msg = errorMessage(src, stepRc);
    sqlite3_close(src);
    if (stepRc != SQLITE_DONE) {
        throw DbError("Gagal memulihkan database: " + msg, stepRc);
    }
    if (finishRc != SQLITE_OK) {
        throw DbError("Gagal menyelesaikan restore", finishRc);
    }
}

}  // namespace db
}  // namespace sia
