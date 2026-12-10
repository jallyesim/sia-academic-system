#ifndef SIA_DB_STATEMENT_HPP
#define SIA_DB_STATEMENT_HPP

#include <sqlite3.h>

#include <string>

#include "db/Database.hpp"

namespace sia {
namespace db {

class Statement {
public:
    Statement(Database& db, const std::string& sql);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    void bindInt(int index, int value);
    void bindInt64(int index, long long value);
    void bindDouble(int index, double value);
    void bindText(int index, const std::string& value);
    void bindNull(int index);

    bool step();
    void execute();
    void reset();

    int columnInt(int index) const;
    long long columnInt64(int index) const;
    double columnDouble(int index) const;
    std::string columnText(int index) const;
    bool columnIsNull(int index) const;

private:
    void checkBind(int rc, int index) const;
    void checkStep(int rc) const;

    sqlite3_stmt* stmt_;
};

}  // namespace db
}  // namespace sia

#endif  // SIA_DB_STATEMENT_HPP
