#ifndef SIA_DB_TRANSACTION_HPP
#define SIA_DB_TRANSACTION_HPP

#include "db/Database.hpp"

namespace sia {
namespace db {

class Transaction {
public:
    explicit Transaction(Database& db);
    ~Transaction();

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    void commit();
    void rollback();
    bool active() const noexcept { return active_; }

private:
    Database& db_;
    bool active_;
};

}  // namespace db
}  // namespace sia

#endif  // SIA_DB_TRANSACTION_HPP
