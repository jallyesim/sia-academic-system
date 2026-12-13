# Status Implementasi & Verifikasi — SIA

Update: 2026-12-13

Legenda: ✅ terverifikasi · ⚠️ terbatas · ❌ belum terverifikasi

| Fitur | Implementasi | Verifikasi | Keterangan |
|---|---|---|---|
| Audit environment | ✅ `docs/00_environment_audit.md` | ✅ | WDAC terdeteksi, GCC 4.9 tidak support C++17 |
| Arsitektur modular header/source | ✅ | ✅ compile | 11 modul `.cpp` + 14 header |
| SQLite `sia.db` sebagai storage utama | ✅ | ✅ | Amalgamation 3.55.0 hash terverifikasi; Python SQLite menguji schema |
| Primary key + AUTOINCREMENT | ✅ | ✅ | 3 tabel |
| Foreign key + cascade | ✅ | ✅ | Diuji via Python SQLite: orphan ditolak, cascade hapus berhasil |
| CHECK / UNIQUE / UNIQUE komposit | ✅ | ✅ | Diuji via Python SQLite: semua constraint ditolak saat dilanggar |
| Index | ✅ | ✅ | 4 index di `schema.sql` |
| CRUD mahasiswa | ✅ | ⚠️ | Compile+link OK; runtime belum diuji |
| CRUD mata kuliah | ✅ | ⚠️ | Compile+link OK; runtime belum diuji |
| CRUD nilai | ✅ | ⚠️ | Compile+link OK; runtime belum diuji |
| Prepared statements | ✅ | ⚠️ | Digunakan di semua repository; runtime belum diuji |
| Linear Search manual | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Binary Search manual | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Bubble Sort manual | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Selection Sort manual | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Merge Sort manual | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Analytics rata-rata | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Analytics distribusi | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Analytics ranking + tie | ✅ | ⚠️ | Kode + test ter-compile; test belum dijalankan |
| Validasi input | ✅ | ⚠️ | `InputValidator`; trim field/nilai (F6, W5) dan validasi tanggal; runtime belum diuji |
| Penanganan error DB | ✅ | ⚠️ | `DbError` + kode extended; cleanup RAII backup/restore, rollback script SQL gagal (F10), runtime belum diuji |
| Transaksi RAII | ✅ | ⚠️ | `Transaction`; test commit/rollback ditambahkan di `test_db.cpp`, runtime belum diuji |
| Backup / restore | ✅ | ⚠️ | SQLite Backup API; guard file-aktif + RAII koneksi/backup (F3), runtime belum diuji; TOCTOU masih ada |
| Dokumentasi + pseudocode + flowchart | ✅ | ✅ | 8 file: `00`–`05`, `09_status.md`, `10_final_audit.md` |
| Test suite | ✅ | ⚠️ | 4 binary ter-compile; **eksekusi diblokir WDAC** |
| Dependency header build | ✅ `-MMD -MP` | ✅ | `tests/test_build_deps.ps1` lolos: ubah header → objek rebuild, `.d` terbentuk |
| Argumen posisional CLI | ✅ | ⚠️ | `test_cli_args.cpp` ter-compile (termasuk mode `BINARY`/`binaryx` ditolak, F7); prilaku runtime belum diuji |

## Bukti kompilasi (terakhir)

Clean rebuild penuh (`build.ps1 clean` → `all` → `tests`) berhasil:

```
build.ps1 -Target all   -> exit 0, build/sia.exe terbentuk
build.ps1 -Target tests -> exit 0, build/test_algorithms.exe,
                           test_analytics.exe, test_db.exe,
                           test_cli_args.exe terbentuk
Compiler: g++.exe (tdm64-1) 4.9.2, default -std=c++1y
Tidak ada error/warning pada kompilasi akhir.
```

Catatan perbaikan: clean rebuild awal menemukan Makefile memakai `cc` (default bawaan GNU
Make) yang tidak tersedia di Windows. Makefile diubah ke `CC = gcc` dan `build.ps1`
meneruskan `CC=gcc`; setelah itu clean rebuild lolos. Ini contoh bug yang hanya muncul
saat build diulang dari nol, bukan saat inkremental.

## Yang masih harus dilakukan pada mesin yang mengizinkan eksekusi

1. `make clean && make run-tests` — jalankan 4 tes, pastikan 0 gagal.
2. `make` lalu `.\build\sia.exe sia.db` — uji alur CLI: schema, seed, CRUD, search, sort, analitik, backup, restore.
3. Uji negatif CLI: NIM duplikat, SKS 9, nilai 101, FK tidak ada, restore file rusak.
4. Jika semua lolos, ubah status di tabel ini dari ⚠️ menjadi ✅ dengan mencantumkan tanggal dan output tes.
