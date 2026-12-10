#ifndef SIA_DB_DATABASE_HPP
#define SIA_DB_DATABASE_HPP

#include <sqlite3.h>

#include <stdexcept>
#include <string>

namespace sia {
namespace db {

class DbError : public std::runtime_error {
public:
    DbError(const std::string& message, int sqliteCode);
    int code() const noexcept { return code_; }

private:
    int code_;
};

class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    sqlite3* raw() noexcept { return db_; }
    const std::string& path() const noexcept { return path_; }

    void execute(const std::string& sql);
    void executeScriptFile(const std::string& path);

    bool hasTable(const std::string& name) const;
    std::string integrityCheck() const;

    void backupTo(const std::string& destination) const;
    void restoreFrom(const std::string& source);

private:
    void applyPragmas();
    void ensureOpen() const;

    sqlite3* db_;
    std::string path_;
    std::string pathIdentity_;  // path absolut saat koneksi dibuka
};

}  // namespace db
}  // namespace sia

#endif  // SIA_DB_DATABASE_HPP
