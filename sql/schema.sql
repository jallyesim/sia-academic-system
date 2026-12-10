-- SIA schema version 1 — SQLite 3.55.0+
-- Idempoten: aman dijalankan berulang kali.

PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;
PRAGMA busy_timeout = 5000;

BEGIN TRANSACTION;

CREATE TABLE IF NOT EXISTS mahasiswa (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    nim            TEXT    NOT NULL UNIQUE CHECK (length(trim(nim)) BETWEEN 3 AND 30),
    nama           TEXT    NOT NULL CHECK (length(trim(nama)) BETWEEN 2 AND 100),
    jenis_kelamin  TEXT    NOT NULL CHECK (jenis_kelamin IN ('L', 'P')),
    tanggal_lahir  TEXT    CHECK (tanggal_lahir IS NULL OR date(tanggal_lahir) IS NOT NULL),
    program_studi  TEXT    NOT NULL CHECK (length(trim(program_studi)) BETWEEN 2 AND 50),
    created_at     TEXT    NOT NULL DEFAULT (datetime('now')),
    updated_at     TEXT    NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS mata_kuliah (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    kode        TEXT    NOT NULL UNIQUE CHECK (length(trim(kode)) BETWEEN 3 AND 20),
    nama        TEXT    NOT NULL CHECK (length(trim(nama)) BETWEEN 2 AND 100),
    sks         INTEGER NOT NULL CHECK (sks BETWEEN 1 AND 6),
    semester    INTEGER NOT NULL CHECK (semester BETWEEN 1 AND 8),
    created_at  TEXT    NOT NULL DEFAULT (datetime('now')),
    updated_at  TEXT    NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS nilai (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    mahasiswa_id    INTEGER NOT NULL,
    mata_kuliah_id  INTEGER NOT NULL,
    nilai_angka     REAL    NOT NULL CHECK (nilai_angka >= 0.0 AND nilai_angka <= 100.0),
    tahun_akademik  TEXT    NOT NULL CHECK (length(tahun_akademik) = 9),
    created_at      TEXT    NOT NULL DEFAULT (datetime('now')),
    updated_at      TEXT    NOT NULL DEFAULT (datetime('now')),
    FOREIGN KEY (mahasiswa_id)   REFERENCES mahasiswa(id)   ON DELETE CASCADE ON UPDATE CASCADE,
    FOREIGN KEY (mata_kuliah_id) REFERENCES mata_kuliah(id) ON DELETE CASCADE ON UPDATE CASCADE,
    UNIQUE (mahasiswa_id, mata_kuliah_id, tahun_akademik)
);

CREATE INDEX IF NOT EXISTS idx_nilai_mahasiswa   ON nilai(mahasiswa_id);
CREATE INDEX IF NOT EXISTS idx_nilai_mk          ON nilai(mata_kuliah_id);
CREATE INDEX IF NOT EXISTS idx_mahasiswa_nama    ON mahasiswa(nama);
CREATE INDEX IF NOT EXISTS idx_mata_kuliah_kode  ON mata_kuliah(kode);

PRAGMA user_version = 1;

COMMIT;
