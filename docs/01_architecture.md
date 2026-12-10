# Arsitektur SIA (Smart Integrated Academic System)

## 1. Prinsip

- **Modular**: setiap lapisan punya header + source terpisah. Dependency mengalir satu arah ke bawah.
- **SQLite sebagai satu-satunya storage**: tidak ada CSV sebagai penyimpanan utama. File database: `sia.db` di root project (atau path yang diberikan via argumen CLI).
- **Prepared statements untuk semua query** yang memakai input: tidak ada concat SQL untuk nilai user.
- **Algoritma manual**: searching dan sorting ditulis sendiri dengan loop/indeks, bukan `std::find`, `std::lower_bound`, atau `std::sort`.
- **RAII**: koneksi dan statement dilepas otomatis lewat destruktor.

## 2. Lapisan

```
┌──────────────────────────────────────────────────────────┐
│ main.cpp                    CLI / orchestrasi perintah   │
├──────────────────────────────────────────────────────────┤
│ service/AcademicService     validasi + koordinasi       │
│ util/InputValidator         validasi input terminal     │
├──────────────────────────────────────────────────────────┤
│ repository/*Repository      CRUD SQL (prepared stmt)    │
│ analytics/Analytics         rata-rata, distribusi, rank │
│ algorithms/Search, Sort     linear/binary; bubble/      │
│                             selection/merge             │
├──────────────────────────────────────────────────────────┤
│ models/*                    struct data (tanpa logika)  │
├──────────────────────────────────────────────────────────┤
│ db/Database, Statement, DbError, Backup                 │
│ sqlite3.c (amalgamation, dikompilasi bersama)           │
└──────────────────────────────────────────────────────────┘
```

Aturan dependency:
- `models` tidak boleh `#include` lapisan lain.
- `db` tidak boleh tahu tentang `models` (generic SQL wrapper).
- `repository` boleh pakai `db` + `models`.
- `service` boleh pakai semua lapisan di bawahnya.
- `main` hanya pakai `service` + `util`.

## 3. Struktur file

```
SIA/
├─ include/
│  ├─ db/Database.hpp          wrapper koneksi, error, transaksi, backup
│  ├─ models/Student.hpp       struct Mahasiswa
│  ├─ models/Course.hpp        struct MataKuliah
│  ├─ models/Grade.hpp         struct Nilai + helper predikat
│  ├─ repository/StudentRepository.hpp
│  ├─ repository/CourseRepository.hpp
│  ├─ repository/GradeRepository.hpp
│  ├─ algorithms/Search.hpp    LinearSearch, BinarySearch (manual)
│  ├─ algorithms/Sort.hpp      bubbleSort, selectionSort, mergeSort
│  ├─ analytics/Analytics.hpp  rata-rata, distribusi, ranking
│  ├─ service/AcademicService.hpp
│  └─ util/InputValidator.hpp
├─ src/...                     implementasi .cpp yang bersesuaian
├─ third_party/sqlite/         sqlite3.c/.h (vendored, 3.55.0)
├─ sql/schema.sql              DDL idempoten
├─ sql/seed.sql                data contoh
├─ tests/                      unit + integrasi + runner
├─ docs/                       dokumen ini + pseudocode + flowchart + status
├─ tools/                      toolchain portabel (gitignored)
├─ build/                      artifact build (gitignored)
├─ Makefile
└─ sia.db                      database utama (dibuat saat runtime)
```

## 4. Alur data (contoh: tambah nilai)

```
CLI → AcademicService.addGrade()
        → InputValidator: nim, kode MK, angka 0..100
        → StudentRepository.findByNim(nim)     [prepared stmt]
        → CourseRepository.findByKode(kode)    [prepared stmt]
        → GradeRepository.insert(...)          [prepared stmt + FK]
        → Database menangkap error → DbError → CLI tampilkan pesan
```

## 5. Penanganan error

- `DbError` (exception) menyimpan pesan dari `sqlite3_errmsg()` dan kode `sqlite3_extended_errcode()`.
- `Statement::step()` melempar `DbError` untuk `SQLITE_ERROR`, `SQLITE_CONSTRAINT`, dll.; `SQLITE_DONE` dan `SQLITE_ROW` bukan error.
- `PRAGMA foreign_keys = ON` **harus** dipanggil setiap koneksi dibuka (default SQLite OFF).
- Transaksi memakai RAII `Transaction`: commit saat destruktor normal, rollback saat exception.
- CLI menangkap `DbError` dan `ValidationError` di `main`, mencetak pesan yang bisa ditindaklanjuti pengguna.

## 6. Backup / pemulihan

- Pakai **SQLite Online Backup API** (`sqlite3_backup_init/step/finish`), bukan `Copy-Item`, agar konsisten saat ada koneksi aktif.
- `backup <file>`: DB aktif → file tujuan.
- `restore <file>`: file sumber → **file temporary**, jalankan `PRAGMA integrity_check`, cek tabel wajib ada; hanya jika lolos, tutup koneksi aktif dan ganti `sia.db`.
- File temporary dibuat di direktori yang sama agar `replace` bersifat atomik di satu volume.

## 7. Rencana implementasi bertahap

| Fase | Isi | Implementasi | Runtime |
|---|---|---|---|
| 0 | Audit environment | ✅ selesai (dokumen ini + `00_environment_audit.md`) | — |
| 1 | Desain DB, arsitektur, schema, pseudocode, flowchart | ✅ selesai | — |
| 2 | `db/` + kompilasi amalgamation + smoke test SQLite | ✅ ada (amalgamation 3.55.0 ter-vendor) | ⚠️ belum diuji |
| 3 | Models + repository CRUD + test integrasi | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 4 | Search + Sort manual + test unit | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 5 | Analytics + test | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 6 | Backup/restore + test | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 7 | CLI + testing end-to-end + dokumentasi final | ✅ ada | ⚠️ CLI/end-to-end belum dijalankan |

> Kolom Implementasi dan Runtime dipisahkan: ✅ pada kolom Implementasi hanya berarti kode/schema/test tersedia dan lolos compile-check per unit (`-fsyntax-only`), **bukan** bukti eksekusi. Link/rebuild penuh terakhir tercatat di `docs/09_status.md`; pengujian runtime belum dilakukan karena WDAC.
