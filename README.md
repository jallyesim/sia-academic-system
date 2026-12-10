# SIA — Smart Integrated Academic System

Aplikasi manajemen akademik berbasis **C++14** (`-std=c++1y`, kompatibel C++17) dengan **SQLite** (`sia.db`) sebagai satu-satunya penyimpanan utama. Tidak ada CSV sebagai database.

## Fitur

- Arsitektur modular: `db`, `models`, `repository`, `algorithms`, `analytics`, `service`, `util`.
- Database relasional dengan primary key, foreign key (`ON DELETE CASCADE`), `CHECK`, `UNIQUE`, dan UNIQUE komposit.
- CRUD mahasiswa, mata kuliah, dan nilai memakai **prepared statements**.
- Searching manual: **Linear Search** dan **Binary Search**.
- Sorting manual: **Bubble Sort**, **Selection Sort**, **Merge Sort**.
- Analytics: rata-rata, distribusi nilai (A–E), ranking dengan tie, rata-rata per mata kuliah.
- Validasi input + penanganan error database (`DbError`, `ValidationError`, transaksi RAII).
- Backup/pulihkan memakai **SQLite Online Backup API**.
- Dokumentasi: `docs/`, pseudocode, flowchart Mermaid, test suite.

## Build

Default proyek adalah **C++14** (`-std=c++1y`) agar kompatibel dengan TDM-GCC 4.9.2.
Pada compiler modern, minta C++17 secara eksplisit.

```powershell
make                    # default C++14 (-std=c++1y) -> build/sia.exe
make CXXSTD=c++17       # compiler modern yang mendukung C++17
make tests              # menghasilkan build/test_*.exe
make run-tests          # build + jalankan tes
```

Tanpa `make` di PATH, jalankan:

```powershell
.\build.ps1 -Target all
.\build.ps1 -Target all -Standard c++17
.\build.ps1 -Target tests
```

Source tidak memakai fitur eksklusif C++17, sehingga tetap dapat dikompilasi dengan
`-std=c++17` pada compiler modern. `build.ps1` otomatis fallback ke `-std=c++1y`
bila `-Standard c++17` diminta pada GCC 4.x.

## Menjalankan

Jalankan dari root project agar path `sql/schema.sql` dan `sql/seed.sql` ditemukan:

```powershell
cd <path-ke-folder-SIA>
.\build\sia.exe sia.db
```

Contoh sesi:

```
sia> schema
sia> seed
sia> mahasiswa lihat nim merge
sia> mahasiswa cari 20230003 binary
sia> nilai tambah
sia> analitik ranking
sia> backup build/cadangan.db
sia> restore build/cadangan.db
sia> keluar
```

Ketik `help` untuk daftar lengkap perintah.

## Verifikasi (penting)

Lihat `docs/09_status.md`. Ringkasnya:

- ✅ Schema SQL diuji dengan Python SQLite 3.49.1: constraint `UNIQUE`, `CHECK`, `FOREIGN KEY`, cascade, dan `integrity_check` lolos.
- ✅ Seluruh source, aplikasi, dan 3 test binary **berhasil di-compile dan di-link** tanpa error.
- ❌ **Tes runtime tidak dijalankan** di mesin ini. Kebijakan WDAC/Device Guard memblokir eksekusi semua `.exe`/`.DLL` baru (detail: `docs/00_environment_audit.md`). Jalankan `make run-tests` di mesin yang diizinkan untuk membuktikan perilaku runtime.

## Struktur

```
include/       header publik per lapisan
src/           implementasi (.cpp)
third_party/   SQLite amalgamation 3.55.0 (vendored)
sql/           schema.sql + seed.sql
tests/         test_algorithms, test_analytics, test_db
docs/          audit, arsitektur, database, pseudocode, flowchart, testing, status
build/         artifact (gitignored)
tools/         toolchain portabel (gitignored, tidak bisa dipakai di mesin ini)
```

