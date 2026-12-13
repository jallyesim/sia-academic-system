
#include "db/Database.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
// POSIX (Linux/macOS): stat() menyediakan device + inode yang identik untuk
// hard link dan symlink yang mengarah ke file yang sama.
#include <sys/stat.h>
#include <sys/types.h>
#endif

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

// Hasil pemeriksaan identitas fisik. `Unknown` tidak boleh diartikan sebagai
// "berbeda": kegagalan membuka/query handle harus membuat operasi gagal
// (fail-closed), bukan melanjutkan backup/restore ke file yang belum terbukti
// berbeda dari database aktif.
enum class FileComparison { Different, Same, Unknown };

#ifdef _WIN32
struct FileHandle {
    HANDLE value = INVALID_HANDLE_VALUE;

    ~FileHandle() {
        if (value != INVALID_HANDLE_VALUE) {
            CloseHandle(value);
            value = INVALID_HANDLE_VALUE;
        }
    }

    FileHandle() = default;
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    // GCC 4.9.2 tidak menjamin copy elision pada `return handle`, jadi pemindahan
    // eksplisit diperlukan untuk menjaga kepemilikan HANDLE tetap tunggal.
    FileHandle(FileHandle&& other) noexcept : value(other.value) {
        other.value = INVALID_HANDLE_VALUE;
    }
    FileHandle& operator=(FileHandle&& other) noexcept {
        if (this != &other) {
            if (value != INVALID_HANDLE_VALUE) {
                CloseHandle(value);
            }
            value = other.value;
            other.value = INVALID_HANDLE_VALUE;
        }
        return *this;
    }
};

// `lastError` diisi segera setelah CreateFileA gagal, agar caller dapat
// membedakan "file belum ada" dari kegagalan lain tanpa kehilangan error code.
FileHandle openForIdentity(const std::string& path, DWORD* lastError = nullptr) {
    FileHandle handle;
    if (lastError != nullptr) {
        *lastError = ERROR_SUCCESS;
    }
    handle.value = CreateFileA(
        path.c_str(), 0,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (handle.value == INVALID_HANDLE_VALUE && lastError != nullptr) {
        *lastError = GetLastError();
    }
    return handle;
}

// Membandingkan volume + file index dari dua handle yang sudah terbuka.
// Identitas diambil dari handle, bukan dari path, sehingga hard link dan alias
// path yang mengarah ke file yang sama terdeteksi.
FileComparison comparePhysicalHandles(const FileHandle& first, const FileHandle& second) {
    BY_HANDLE_FILE_INFORMATION firstInfo;
    BY_HANDLE_FILE_INFORMATION secondInfo;

    if (first.value == INVALID_HANDLE_VALUE || second.value == INVALID_HANDLE_VALUE) {
        return FileComparison::Unknown;
    }
    if (GetFileInformationByHandle(first.value, &firstInfo) == 0 ||
        GetFileInformationByHandle(second.value, &secondInfo) == 0) {
        return FileComparison::Unknown;
    }

    const bool same =
        firstInfo.dwVolumeSerialNumber == secondInfo.dwVolumeSerialNumber &&
        firstInfo.nFileIndexHigh == secondInfo.nFileIndexHigh &&
        firstInfo.nFileIndexLow == secondInfo.nFileIndexLow;
    return same ? FileComparison::Same : FileComparison::Different;
}

// Pemisahan path Windows menjadi direktori induk dan komponen nama terakhir.
bool splitWindowsParentAndLeaf(const std::string& path, std::string& parent,
                               std::string& leaf) {
    const std::size_t sep = path.find_last_of("\\/");
    if (sep == std::string::npos) {
        parent = ".";
        leaf = path;
    } else {
        parent = path.substr(0, sep);
        // "c:/file" harus menghasilkan induk "c:/", bukan "c:" (drive-relative).
        if (parent.size() == 2 && parent[1] == ':') {
            parent += "/";
        } else if (parent.empty()) {
            parent = "/";
        }
        leaf = path.substr(sep + 1);
    }
    return !leaf.empty() && leaf != "." && leaf != "..";
}

// Candidate belum ada: verifikasi induknya melalui handle (mengikuti symlink/
// junction) dan bandingkan komponen nama. Kegagalan => Unknown (fail-closed).
FileComparison compareWindowsWithMissingCandidate(const std::string& active,
                                                  const std::string& candidate) {
    std::string activeParent;
    std::string activeLeaf;
    std::string candidateParent;
    std::string candidateLeaf;

    if (!splitWindowsParentAndLeaf(active, activeParent, activeLeaf) ||
        !splitWindowsParentAndLeaf(candidate, candidateParent, candidateLeaf)) {
        return FileComparison::Unknown;
    }

    FileHandle activeDir = openForIdentity(activeParent);
    FileHandle candidateDir = openForIdentity(candidateParent);
    const FileComparison dirs = comparePhysicalHandles(activeDir, candidateDir);
    if (dirs == FileComparison::Unknown) {
        return FileComparison::Unknown;
    }

    if (activeLeaf == candidateLeaf && dirs == FileComparison::Same) {
        return FileComparison::Same;
    }
    return FileComparison::Different;
}
#else
#include <cerrno>

// Pemeriksaan identitas file untuk Linux/macOS. `stat()` mengikuti symlink,
// sehingga dua path yang menuju inode yang sama terdeteksi sebagai Same.
// Kegagalan stat() => Unknown (fail-closed), bukan Different.
FileComparison comparePosixFiles(const std::string& first, const std::string& second) {
    struct stat firstInfo;
    struct stat secondInfo;

    if (::stat(first.c_str(), &firstInfo) != 0 ||
        ::stat(second.c_str(), &secondInfo) != 0) {
        return FileComparison::Unknown;
    }

    const bool same = firstInfo.st_dev == secondInfo.st_dev &&
                      firstInfo.st_ino == secondInfo.st_ino;
    return same ? FileComparison::Same : FileComparison::Different;
}

// Pemisahan path menjadi direktori induk dan komponen nama terakhir.
// Mengembalikan false bila path tidak memiliki komponen nama yang bermakna.
bool splitParentAndLeaf(const std::string& path, std::string& parent,
                        std::string& leaf) {
    const std::size_t slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        parent = ".";
        leaf = path;
    } else {
        parent = slash == 0 ? "/" : path.substr(0, slash);
        leaf = path.substr(slash + 1);
    }
    return !leaf.empty() && leaf != "." && leaf != "..";
}

// Candidate belum ada di disk. Verifikasi secara tidak langsung: direktori
// induk harus dapat di-stat dan nama file harus berbeda dari nama file aktif.
// Ini BUKAN bukti bahwa candidate tidak akan menjadi file yang sama — symlink
// pada induk atau perubahan path setelah pemeriksaan tetap mungkin (TOCTOU).
// Kegagalan memeriksa induk/komponen => Unknown (fail-closed).
FileComparison comparePosixWithMissingCandidate(const std::string& active,
                                                const std::string& candidate) {
    std::string activeParent;
    std::string activeLeaf;
    std::string candidateParent;
    std::string candidateLeaf;

    if (!splitParentAndLeaf(active, activeParent, activeLeaf) ||
        !splitParentAndLeaf(candidate, candidateParent, candidateLeaf)) {
        return FileComparison::Unknown;
    }

    struct stat activeDirInfo;
    struct stat candidateDirInfo;
    if (::stat(activeParent.c_str(), &activeDirInfo) != 0 ||
        ::stat(candidateParent.c_str(), &candidateDirInfo) != 0) {
        return FileComparison::Unknown;
    }

    // Nama berbeda dan direktori induk bukan inode yang sama dengan database
    // aktif => calon file baru tidak menunjuk file aktif.
    if (activeLeaf == candidateLeaf &&
        activeDirInfo.st_dev == candidateDirInfo.st_dev &&
        activeDirInfo.st_ino == candidateDirInfo.st_ino) {
        return FileComparison::Same;
    }
    return FileComparison::Different;
}
#endif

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

// Identitas file database dihitung sekali saat koneksi dibuka.
// ":memory:" (atau path kosong) sengaja tidak punya identitas file: tidak ada
// file di disk yang bisa dibandingkan dengan sumber/tujuan backup. Mode URI
// SQLite tidak diaktifkan, sehingga ":memory:" selalu berarti DB anonim.
std::string fileIdentity(const std::string& path) {
    if (path.empty() || path == ":memory:") {
        return std::string();
    }
    return absolutePath(path);
}

// Memastikan tujuan atau sumber bukan file database aktif.
// Mengembalikan Unknown bila identitas fisik tidak dapat diverifikasi; caller
// wajib memperlakukannya sebagai kegagalan, bukan sebagai bukti "file berbeda".
FileComparison compareDatabaseFile(
    const std::string& activeIdentity,
    const std::string& candidatePath) {

    if (activeIdentity.empty()) {
        return FileComparison::Different;
    }

    if (absolutePath(candidatePath) == activeIdentity) {
        return FileComparison::Same;
    }

#ifdef _WIN32
    // Handle hanya hidup sampai fungsi ini kembali. FILE_SHARE_DELETE membuat
    // path dapat direname/dihapus dan dibuat ulang oleh proses lain bahkan
    // selagi handle terbuka, jadi ini TIDAK menjamin SQLite membuka file yang
    // sama seperti yang diperiksa di sini: jendela TOCTOU masih ada.
    // Gunakan path absolut yang disimpan saat koneksi dibuka, bukan activePath
    // yang mungkin relatif terhadap working directory saat ini.
    FileHandle active = openForIdentity(activeIdentity);
    DWORD candidateError = ERROR_SUCCESS;
    FileHandle candidate = openForIdentity(candidatePath, &candidateError);
    if (candidate.value == INVALID_HANDLE_VALUE) {
        // Error diambil segera di openForIdentity(). Hanya "file/path tidak
        // ditemukan" yang boleh masuk fallback; error lain => Unknown.
        if (candidateError == ERROR_FILE_NOT_FOUND ||
            candidateError == ERROR_PATH_NOT_FOUND) {
            // Kegagalan membuka/memeriksa direktori induk juga => Unknown.
            return compareWindowsWithMissingCandidate(activeIdentity, candidatePath);
        }
        return FileComparison::Unknown;
    }
    return comparePhysicalHandles(active, candidate);
#else
    // stat() juga memiliki jendela TOCTOU: file dapat diubah antara pemeriksaan
    // identitas dan pembukaan oleh SQLite. Tidak diklaim tereliminasi.
    struct stat candidateInfo;
    if (::stat(candidatePath.c_str(), &candidateInfo) != 0) {
        const int statError = errno;
        // Hanya ENOENT (atau ENOTDIR pada komponen induk) yang berarti path
        // benar-benar tidak memiliki entri. Error lain => Unknown.
        if (statError == ENOENT || statError == ENOTDIR) {
            // lstat membedakan symlink rusak (entri ada) dari path yang sungguh
            // belum ada. Symlink rusak tetap Unknown, bukan Different.
            struct stat linkInfo;
            if (::lstat(candidatePath.c_str(), &linkInfo) == 0) {
                return FileComparison::Unknown;
            }
            const int linkError = errno;
            if (linkError != ENOENT && linkError != ENOTDIR) {
                return FileComparison::Unknown;
            }
            return comparePosixWithMissingCandidate(activeIdentity, candidatePath);
        }
        return FileComparison::Unknown;
    }
    return comparePosixFiles(activeIdentity, candidatePath);
#endif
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
    const char* sql =
        "SELECT 1 FROM sqlite_master WHERE type='table' AND name=? LIMIT 1";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        throw DbError("Gagal memeriksa tabel: " + errorMessage(db, rc), rc);
    }

    rc = sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(stmt);
        throw DbError("Gagal mengikat parameter tabel: " + errorMessage(db, rc), rc);
    }

    rc = sqlite3_step(stmt);
    const bool found = (rc == SQLITE_ROW);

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
    int rc = sqlite3_prepare_v2(
        db, "PRAGMA integrity_check;", -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
        throw DbError(
            "Gagal menjalankan integrity_check: " + errorMessage(db, rc), rc);
    }

    std::vector<std::string> results;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        results.push_back(
            text == nullptr
                ? std::string()
                : reinterpret_cast<const char*>(text));
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        throw DbError(
            "Gagal menjalankan integrity_check: " + errorMessage(db, rc), rc);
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

// Membandingkan identitas file dengan aman: hanya Different yang diizinkan
// melanjutkan operasi. Same ditolak, Unknown menggagalkan dengan DbError.
void requireDifferentDatabaseFile(
    const std::string& activeIdentity,
    const std::string& candidatePath,
    const std::string& role) {

    const FileComparison comparison =
        compareDatabaseFile(activeIdentity, candidatePath);

    if (comparison == FileComparison::Same) {
        throw DbError(role + " tidak boleh sama dengan database aktif: " + candidatePath,
                      SQLITE_MISUSE);
    }
    if (comparison == FileComparison::Unknown) {
        throw DbError("Tidak dapat memverifikasi identitas " + role + ": " + candidatePath,
                      SQLITE_CANTOPEN);
    }
}

// RAII untuk koneksi SQLite. Memanggil sqlite3_close() otomatis pada jalur
// normal maupun exception. Tidak melempar dari destruktor agar exception asli
// tidak tertutupi; return code sqlite3_close() dicatat dan bisa dibaca caller
// lewat closeRc(). Keberhasilan penutupan bergantung pada tidak adanya
// statement/resource SQLite lain yang masih aktif.
class ConnectionGuard {
public:
    explicit ConnectionGuard(sqlite3* db = nullptr) noexcept
        : db_(db), closeRc_(SQLITE_OK) {}
    ~ConnectionGuard() {
        close();
    }

    ConnectionGuard(const ConnectionGuard&) = delete;
    ConnectionGuard& operator=(const ConnectionGuard&) = delete;

    ConnectionGuard(ConnectionGuard&& other) noexcept
        : db_(other.db_), closeRc_(other.closeRc_) {
        other.db_ = nullptr;
        other.closeRc_ = SQLITE_OK;
    }
    ConnectionGuard& operator=(ConnectionGuard&& other) noexcept {
        if (this != &other) {
            close();
            db_ = other.db_;
            closeRc_ = other.closeRc_;
            other.db_ = nullptr;
            other.closeRc_ = SQLITE_OK;
        }
        return *this;
    }

    sqlite3* get() const noexcept { return db_; }

    int close() noexcept {
        if (db_ == nullptr) {
            return closeRc_;
        }
        closeRc_ = sqlite3_close(db_);
        db_ = nullptr;
        return closeRc_;
    }

    int closeRc() const noexcept { return closeRc_; }

    sqlite3* release() noexcept {
        sqlite3* value = db_;
        db_ = nullptr;
        closeRc_ = SQLITE_OK;
        return value;
    }

private:
    sqlite3* db_;
    int closeRc_;
};

// RAII untuk sqlite3_backup: selalu memanggil sqlite3_backup_finish() setelah
// sqlite3_backup_init() berhasil, termasuk saat sqlite3_backup_step() melempar.
class BackupGuard {
public:
    explicit BackupGuard(sqlite3_backup* backup) noexcept
        : backup_(backup), finishRc_(SQLITE_OK) {}
    ~BackupGuard() {
        if (backup_ != nullptr) {
            finishRc_ = sqlite3_backup_finish(backup_);
            backup_ = nullptr;
        }
    }

    BackupGuard(const BackupGuard&) = delete;
    BackupGuard& operator=(const BackupGuard&) = delete;

    sqlite3_backup* get() const noexcept { return backup_; }

    int finish() noexcept {
        if (backup_ == nullptr) {
            return finishRc_;
        }
        finishRc_ = sqlite3_backup_finish(backup_);
        backup_ = nullptr;
        return finishRc_;
    }

private:
    sqlite3_backup* backup_;
    int finishRc_;
};

sqlite3* openDatabase(
    const std::string& path,
    int flags,
    const std::string& context) {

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
    : db_(openDatabase(
          path,
          SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
          "Gagal membuka database")),
      path_(path),
      pathIdentity_(fileIdentity(path)) {
    // Destruktor tidak dipanggil bila konstruksi gagal, jadi tutup koneksi
    // sendiri bila applyPragmas() melempar.
    try {
        applyPragmas();
    } catch (...) {
        sqlite3_close(db_);
        db_ = nullptr;
        throw;
    }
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

    const bool startedOutsideTransaction =
        sqlite3_get_autocommit(db_) != 0;

    try {
        execute(buffer.str());
    } catch (...) {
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

    requireDifferentDatabaseFile(pathIdentity_, destination, "tujuan backup");

    ConnectionGuard dst(openDatabase(
        destination,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
        "Gagal membuka file backup"));

    sqlite3_backup* raw =
        sqlite3_backup_init(dst.get(), "main", db_, "main");

    if (raw == nullptr) {
        // errorCode pada dst mengembalikan extended code terakhir dari koneksi itu.
        throw DbError("Gagal memulai backup: " + errorMessage(dst.get(), SQLITE_ERROR),
                      errorCode(dst.get(), SQLITE_ERROR));
    }

    int stepRc = SQLITE_ERROR;
    int stepCode = SQLITE_ERROR;
    std::string stepMsg;
    int finishRc = SQLITE_OK;
    {
        BackupGuard backup(raw);
        stepRc = sqlite3_backup_step(backup.get(), -1);
        // Pesan diambil dari dst (tujuan backup), bukan sumber. Kode memakai
        // hasil step langsung agar tidak mengambil extended code yang kebetulan
        // tersimpan di koneksi.
        stepCode = stepRc;
        stepMsg = errorMessage(dst.get(), stepRc);
        // Panggil finish tepat di sini agar kodenya dapat diperiksa; destruktor
        // tidak akan memanggilnya lagi (pointer di-set ke nullptr).
        finishRc = backup.finish();
    }

    if (stepRc != SQLITE_DONE) {
        throw DbError("Gagal menyalin database: " + stepMsg, stepCode);
    }
    if (finishRc != SQLITE_OK) {
        throw DbError("Gagal menyelesaikan backup", finishRc);
    }
}

void Database::restoreFrom(const std::string& source) {
    ensureOpen();

    requireDifferentDatabaseFile(pathIdentity_, source, "sumber restore");

    if (!fileExists(source)) {
        throw DbError("File backup tidak ditemukan: " + source, SQLITE_CANTOPEN);
    }

    // Validasi sumber sebelum menimpa database yang sedang aktif.
    // Scope eksplisit memastikan `check` ditutup oleh ConnectionGuard sebelum
    // koneksi `src` dibuka, baik pada jalur normal maupun exception.
    {
        ConnectionGuard check(openDatabase(
            source, SQLITE_OPEN_READONLY, "Gagal membaca file backup"));

        const std::string integrity = rawIntegrityCheck(check.get());

        if (integrity != "ok") {
            throw DbError("File backup rusak: " + integrity, SQLITE_CORRUPT);
        }

        const char* required[] = {"mahasiswa", "mata_kuliah", "nilai"};

        for (std::size_t i = 0; i < 3; ++i) {
            if (!rawHasTable(check.get(), required[i])) {
                throw DbError(
                    "File backup tidak memiliki tabel: " + std::string(required[i]),
                    SQLITE_ERROR);
            }
        }
    }

    ConnectionGuard src(openDatabase(
        source, SQLITE_OPEN_READONLY, "Gagal membaca file backup"));

    sqlite3_backup* raw =
        sqlite3_backup_init(db_, "main", src.get(), "main");

    if (raw == nullptr) {
        // SQLite menyimpan error backup_init pada koneksi tujuan (db_).
        throw DbError("Gagal memulai restore: " + errorMessage(db_, SQLITE_ERROR),
                      errorCode(db_, SQLITE_ERROR));
    }

    int stepRc = SQLITE_ERROR;
    int stepCode = SQLITE_ERROR;
    std::string stepMsg;
    int finishRc = SQLITE_OK;
    {
        BackupGuard backup(raw);
        stepRc = sqlite3_backup_step(backup.get(), -1);
        // Restore menimpa db_ (tujuan), jadi pesan diambil dari db_, bukan src.
        // Kode memakai hasil step langsung, bukan extended code koneksi.
        stepCode = stepRc;
        stepMsg = errorMessage(db_, stepRc);
        finishRc = backup.finish();
    }

    if (stepRc != SQLITE_DONE) {
        throw DbError("Gagal memulihkan database: " + stepMsg, stepCode);
    }
    if (finishRc != SQLITE_OK) {
        throw DbError("Gagal menyelesaikan restore", finishRc);
    }
}

}  // namespace db
}  // namespace sia
