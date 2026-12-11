# Arsitektur SIA (Smart Integrated Academic System)

## 1. Prinsip

- **Modular**: setiap lapisan memiliki header dan source yang terpisah. Dependency mengalir sesuai tanggung jawab masing-masing lapisan.
- **SQLite sebagai satu-satunya storage**: tidak menggunakan CSV sebagai penyimpanan utama. Database default adalah `sia.db` di root project atau path yang diberikan melalui argumen CLI.
- **Prepared statements**: query yang menggunakan input pengguna memakai parameter binding, bukan menggabungkan nilai pengguna langsung ke SQL.
- **Algoritma manual**: searching dan sorting diimplementasikan sendiri menggunakan loop dan indeks, bukan `std::find`, `std::lower_bound`, atau `std::sort`.
- **RAII**: pengelolaan resource database, statement, dan transaksi menggunakan siklus hidup objek C++.

## 2. Lapisan

```text
┌──────────────────────────────────────────────────────────────┐
│ main.cpp                    CLI / composition root           │
│                             input, output, command flow      │
├──────────────────────────────────────────────────────────────┤
│ service/AcademicService     koordinasi operasi akademik      │
│ util/InputValidator         validasi input                   │
├──────────────────────────────────────────────────────────────┤
│ repository/*Repository      akses data dan CRUD SQL          │
│ analytics/Analytics         rata-rata, distribusi, ranking   │
│ algorithms/Search, Sort     algoritma pencarian dan sorting  │
├──────────────────────────────────────────────────────────────┤
│ models/*                    struktur data akademik           │
├──────────────────────────────────────────────────────────────┤
│ db/Database + DbError       koneksi dan penanganan error     │
│ db/Statement                prepared statement               │
│ db/Transaction              pengelolaan transaksi            │
│ SQLite amalgamation         implementasi SQLite              │
└──────────────────────────────────────────────────────────────┘
```

Aturan dependency:

- `models` tidak bergantung pada lapisan lain.
- `db` tidak bergantung pada `models` karena berfungsi sebagai wrapper database generik.
- `repository` menggunakan `db` dan `models`.
- `service` mengoordinasikan repository, analytics, algorithms, models, database, dan utilitas.
- `main` secara langsung menggunakan `db`, `models`, `service`, dan `util` untuk merangkai aplikasi serta menangani CLI.
- Tipe analytics yang digunakan CLI diperoleh melalui API `AcademicService`, bukan melalui include langsung `Analytics.hpp`.
- `Statement` dan `Transaction` menggunakan `Database` sebagai pengelola koneksi.

## 3. Struktur file

```text
SIA/
├─ include/
│  ├─ db/
│  │  ├─ Database.hpp
│  │  ├─ Statement.hpp
│  │  └─ Transaction.hpp
│  ├─ models/
│  │  ├─ Student.hpp
│  │  ├─ Course.hpp
│  │  └─ Grade.hpp
│  ├─ repository/
│  │  ├─ StudentRepository.hpp
│  │  ├─ CourseRepository.hpp
│  │  └─ GradeRepository.hpp
│  ├─ algorithms/
│  │  ├─ Search.hpp
│  │  └─ Sort.hpp
│  ├─ analytics/Analytics.hpp
│  ├─ service/AcademicService.hpp
│  └─ util/InputValidator.hpp
├─ src/
│  ├─ main.cpp
│  ├─ db/
│  │  ├─ Database.cpp
│  │  ├─ Statement.cpp
│  │  └─ Transaction.cpp
│  ├─ models/Grade.cpp
│  ├─ repository/
│  │  ├─ StudentRepository.cpp
│  │  ├─ CourseRepository.cpp
│  │  └─ GradeRepository.cpp
│  ├─ analytics/Analytics.cpp
│  ├─ service/AcademicService.cpp
│  └─ util/InputValidator.cpp
├─ third_party/sqlite/         SQLite amalgamation 3.55.0
├─ sql/
│  ├─ schema.sql
│  └─ seed.sql
├─ tests/
│  ├─ test_algorithms.cpp
│  ├─ test_analytics.cpp
│  ├─ test_cli_args.cpp
│  ├─ test_db.cpp
│  ├─ test_common.hpp
│  └─ test_build_deps.ps1
├─ docs/                       dokumentasi proyek
├─ tools/                      SQLite tools dan compiler probe (gitignored)
├─ build/                      hasil kompilasi (gitignored)
├─ Makefile
├─ build.ps1
└─ sia.db                      database runtime (tidak disimpan di Git)
```

## 4. Alur data (contoh: tambah nilai)

```text
CLI → AcademicService.addGrade()
        → InputValidator: NIM, kode MK, angka 0..100
        → StudentRepository.findByNim(nim)     [prepared statement]
        → CourseRepository.findByKode(kode)    [prepared statement]
        → GradeRepository.insert(...)          [prepared statement + FK]
        → Database menangkap error → DbError → CLI menampilkan pesan
```

## 5. Penanganan error

- `DbError` (exception) menyimpan pesan dari `sqlite3_errmsg()` dan kode `sqlite3_extended_errcode()`.
- `Statement::step()` melempar `DbError` untuk `SQLITE_ERROR`, `SQLITE_CONSTRAINT`, dan kode error SQLite lainnya; `SQLITE_DONE` dan `SQLITE_ROW` bukan error.
- `PRAGMA foreign_keys = ON` harus diterapkan pada setiap koneksi database (default SQLite OFF).
- Transaksi memakai RAII `Transaction`: `commit()` menyimpan perubahan, `rollback()` membatalkannya, dan destruktor otomatis melakukan rollback jika transaksi masih aktif.
- CLI menangkap `DbError` dan `ValidationError` di `main`, lalu mencetak pesan yang bisa ditindaklanjuti pengguna.

## 6. Backup / pemulihan

- Menggunakan **SQLite Online Backup API** (`sqlite3_backup_init/step/finish`) untuk menyalin database.
- `backup <file>`: database aktif → file tujuan.
- `restore <file>`: memvalidasi file sumber sebelum pemulihan.
- Validasi restore mencakup `PRAGMA integrity_check` dan pemeriksaan tiga tabel wajib: `mahasiswa`, `mata_kuliah`, dan `nilai`.
- Jika validasi lolos, SQLite Online Backup API menyalin database sumber langsung ke koneksi database aktif.
- Implementasi saat ini tidak menggunakan file temporary atau atomic replace.

## 7. Rencana implementasi bertahap

| Fase | Isi | Implementasi | Runtime |
|---|---|---|---|
| 0 | Audit environment | ✅ selesai (`docs/00_environment_audit.md`) | — |
| 1 | Desain DB, arsitektur, schema, pseudocode, flowchart | ✅ selesai | — |
| 2 | `db/` + kompilasi amalgamation + smoke test SQLite | ✅ ada (amalgamation 3.55.0 ter-vendor) | ⚠️ belum diuji |
| 3 | Models + repository CRUD + test integrasi | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 4 | Search + Sort manual + test unit | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 5 | Analytics + test | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 6 | Backup/restore + test | ✅ ada + test ter-compile | ⚠️ test belum dijalankan |
| 7 | CLI + testing end-to-end + dokumentasi final | ✅ ada | ⚠️ CLI/end-to-end belum dijalankan |

> Kolom Implementasi dan Runtime dipisahkan: status Implementasi menunjukkan bahwa kode, schema, atau test pada fase terkait tersedia. Hasil kompilasi dan linking test yang berhasil tercatat di `docs/09_status.md`. Hal ini bukan bukti bahwa test berhasil dijalankan. Pengujian runtime dan CLI end-to-end belum dilakukan karena eksekusi binary dibatasi kebijakan WDAC.
