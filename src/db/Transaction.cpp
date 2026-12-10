#include "db/Transaction.hpp"

namespace sia {
namespace db {

Transaction::Transaction(Database& db) : db_(db), active_(false) {
    db_.execute("BEGIN TRANSACTION;");
    active_ = true;
}

Transaction::~Transaction() {
    if (active_) {
        try {
            db_.execute("ROLLBACK;");
        } catch (...) {
            // Destruktor tidak boleh melempar; rollback gagal dilaporkan oleh pemanggil.
        }
    }
}

void Transaction::commit() {
    if (!active_) {
        throw DbError("Transaksi sudah tidak aktif", SQLITE_MISUSE);
    }
    db_.execute("COMMIT;");
    active_ = false;
}

void Transaction::rollback() {
    if (!active_) {
        throw DbError("Transaksi sudah tidak aktif", SQLITE_MISUSE);
    }
    db_.execute("ROLLBACK;");
    active_ = false;
}

}  // namespace db
}  // namespace sia
