# Audit Final Proyek SIA — PASS / WARNING / FAIL / NOT TESTED

Tanggal: 2026-12-13 (audit lanjutan sinkronisasi F1/F2/F4/F5/F7/F10; temuan awal 2026-12-08)
Ruang lingkup: seluruh `direktori root repository`
Metode: audit statis (baca source, SQL, docs, build config) + verifikasi schema dengan Python SQLite. **Tidak ada `.exe`/`.DLL` yang dijalankan** — WDAC masih memblokir eksekusi.

## 0. Catatan proses

- Hasil **keempat auditor paralel sebelumnya masih tersedia** di sesi ini (DB, algoritma/analytics, CLI/build, struktur/dokumentasi). Audit **tidak diulang dari nol**; temuan mereka dikumpulkan lalu diverifikasi langsung terhadap source pada sesi ini.
- Pemeriksaan compiler dengan flag ketat (`-Wshadow -Wconversion -Wsign-conversion -Wformat=2 -Wcast-qual -Wold-style-cast`) sudah dilakukan sebelumnya; hanya peringatan kosmetik (makro `SQLITE_TRANSIENT` dari header SQLite dan shadowing nama parameter).
- Laporan di path ini ternyata **sudah ada** dari sesi sebelumnya. File tersebut **ditimpa** agar sesuai format kategori yang diminta. **Tidak ada source code, Makefile, atau status runtime yang diubah oleh audit ini.**

### 0.1 Status remediasi Phase 1 (2026-12-09)

- **F1 — DIPERBAIKI.** `Makefile` kini memakai `-MMD -MP` dan `-include $(wildcard $(BUILD)/*.d)`. Bukti: `tests/test_build_deps.ps1` → PASS (ubah header memicu rebuild objek, `.d` terbentuk). Clean rebuild tetap exit 0.
- **F2 — DIPERBAIKI (compile-checked, belum runtime).** `src/main.cpp` mengonsumsi token posisional ID/path lebih dulu, meminta input hanya bila token tidak ada, dan menolak token sisa/salah format lewat `InputValidator::id`, `InputValidator::searchMode`, dan `ensureNoExtra`. Test baru `tests/test_cli_args.cpp` ter-compile; eksekusinya masih diblokir WDAC.
- F3–F10 dan W1–W13 **belum disentuh pada fase audit 2026-12-09 ini saja**; status terkini mengikuti §0.2–§0.4 dan entri masing-masing di §2–§3.

### 0.2 Status remediasi F8 (2026-12-09)

- **F8 — SELESAI.** ID literal `mahasiswa_id=1..8` / `mata_kuliah_id=1..5` pada blok nilai `sql/seed.sql` sudah diganti dengan pemetaan identitas stabil: staging `CREATE TEMP TABLE seed_nilai(nim, kode, nilai_angka, tahun_akademik)`, lalu `INSERT INTO nilai … SELECT (SELECT id FROM mahasiswa WHERE nim = s.nim), (SELECT id FROM mata_kuliah WHERE kode = s.kode), …`. Nilai tidak lagi bergantung pada urutan insert atau ID autoincrement.
- **Atomicity.** Seluruh seed berjalan dalam satu `BEGIN TRANSACTION` … `COMMIT` (`sql/seed.sql:6,70`), dengan `PRAGMA foreign_keys = ON` sebelum `BEGIN` (`sql/seed.sql:4`). `COMMIT` adalah pernyataan terakhir sehingga `sqlite3_exec` berhenti pada error pertama dan `COMMIT` tidak pernah dieksekusi. Rollback dilakukan oleh `Database::executeScriptFile()` (`src/db/Database.cpp:189-207`), yang memeriksa `sqlite3_get_autocommit()` lalu memanggil `rollbackIfActive()` tanpa menutupi error asli.
- **Referensi tidak ditemukan.** Subquery NIM/kode menghasilkan `NULL` sehingga kolom `NOT NULL` (`nilai.mahasiswa_id` / `nilai.mata_kuliah_id`) gagal diisi: seed berhenti dengan `NOT NULL constraint failed: nilai.<kolom>` dan seluruh transaksi dibatalkan. `INSERT OR IGNORE` pada blok nilai dihapus agar error ini tidak lagi ditelan diam-diam (sebelumnya baris yang referensinya hilang bisa dilewati tanpa pesan).
- **Idempotensi.** `INSERT OR IGNORE` untuk mahasiswa/MK dipertahankan; nilai memakai `WHERE NOT EXISTS` pada `(mahasiswa_id, mata_kuliah_id, tahun_akademik)` yang sepadan dengan `UNIQUE` di schema. `DROP TABLE IF EXISTS seed_nilai` di awal transaksi menjaga retry tetap bersih. Pemetaan NIM/kode dan 20 baris nilai tidak berubah.
- **Hasil verifikasi SQLite in-memory** (Python 3.12 / SQLite 3.49.1, database `:memory:`, plus satu skenario pada file sementara dengan WAL): seed normal = 8 mahasiswa / 5 mata kuliah / 20 nilai; seed dijalankan dua kali tetap 8/5/20 tanpa duplikasi; NIM dan kode MK yang tidak ditemukan gagal dengan error `NOT NULL`; rollback mengembalikan ketiga tabel ke `(0, 0, 0)` (sebelum rollback `(8, 5, 0)`, membuktikan mahasiswa dan MK sudah diproses lalu ikut dibatalkan); retry setelah kegagalan berhasil 8/5/20; `PRAGMA foreign_key_check` kosong; TEMP TABLE tidak tertinggal.
- **Bukan runtime test aplikasi C++.** Seluruh pengujian di atas adalah eksekusi SQL melalui Python `sqlite3` — bukan `.exe`, bukan test suite C++, dan bukan CLI SIA. Status runtime aplikasi tetap **NOT TESTED** sesuai §4.

### 0.3 Status remediasi F9 (2026-12-09)

- **F9 — SELESAI (perbaikan dokumentasi saja).** Tujuh ketidaksesuaian dokumen vs kode diperbaiki pada lima file, tanpa mengubah source code, header, SQL schema, database, atau konfigurasi build.
- **File dan perubahan:**
  - `docs/01_architecture.md` — `findByCode` → `findByKode` (baris 106); tabel fase 2–7 diisi ulang dan dipecah menjadi kolom **Implementasi** vs **Runtime** (baris 100–109).
  - `docs/03_pseudocode.md` — §6 diganti alur nyata `AcademicService.addGrade(nim, kode, nilaiAngka, tahun)` → resolve NIM/kode via `findByNim`/`findByKode` → `GradeRepository.insert(grade)` (baris 98); `sqlite3_backup_step(bak, 100)` → `sqlite3_backup_step(bak, -1)` (baris 168).
  - `docs/04_flowcharts.md` — label `cari`/`urut` diganti `mahasiswa cari` / `mahasiswa lihat` (baris 14–15).
  - `docs/09_status.md` — klaim `docs/00`–`docs/09` diganti daftar nyata 8 file: `00`–`05`, `09_status.md`, `10_final_audit.md` (baris 32).
  - `docs/02_database_design.md` — CHECK tanggal lahir ditulis identik dengan `sql/schema.sql:14`: `CHECK (tanggal_lahir IS NULL OR date(tanggal_lahir) IS NOT NULL)`, plus catatan bahwa `date()` menormalkan tanggal kalender yang tidak ada (baris 49).
- **Verifikasi:** nama API dokumen dicocokkan ulang dengan header/source (`CourseRepository::findByKode` di `include/repository/CourseRepository.hpp:24`; `StudentRepository::findByNim` di `:24`; `GradeRepository::insert` di `include/repository/GradeRepository.hpp:18`; `AcademicService::addGrade` di `include/service/AcademicService.hpp:42`, implementasi `src/service/AcademicService.cpp:141-152`); nilai `-1` pada backup dicocokkan dengan `src/db/Database.cpp:236,286`; perintah flowchart dicocokkan dengan `src/main.cpp:54,139-155,293-330`; daftar dokumen dicocokkan dengan isi folder `docs/`; CHECK tanggal dicocokkan dengan `sql/schema.sql:14`. Tidak ada string lama yang tersisa di kelima file (selain kutipan historis F9 di laporan ini).
- **Bukan perbaikan bug runtime.** F9 adalah drift dokumentasi: tidak ada perilaku aplikasi yang berubah, tidak ada `.exe`/test suite/CLI yang dijalankan, dan tidak ada klaim runtime baru. Kolom Runtime pada `docs/01` dan status di `docs/09` tetap ⚠️ "belum diuji"; status runtime C++ tetap **NOT TESTED** sesuai §4.

### 0.4 Status remediasi F1/F2/F5/F7/F10 dan sinkronisasi F4 (2026-12-13)

- **F1 — SELESAI (DIPERBAIKI).** `Makefile:14-15` memakai `-MMD -MP` untuk CXXFLAGS dan CFLAGS; `Makefile:18` memuat `-include $(wildcard $(BUILD)/*.d)`. Bukti: `tests/test_build_deps.ps1` → PASS (ubah header memicu rebuild objek, `.d` terbentuk). Entri FAIL lama di §2 kini kedaluwarsa.
- **F2 — SELESAI (DIPERBAIKI, compile-checked, belum runtime).** `src/main.cpp:32` `readIdArg` mengonsumsi token posisional lebih dulu; `ensureNoExtra` (`:40`) menolak token sisa; handler `mahasiswa ubah/hapus`, `matakuliah`, `nilai`, `backup` (`:306-314`) dan `restore` (`:315-323`) memakai pola yang sama. `test_cli_args.cpp` ter-compile; eksekusi tetap diblokir WDAC.
- **F5 — SELESAI (DOKUMEN SESUAI KODE).** `docs/01_architecture.md:116` kini menyatakan `commit()` menyimpan, `rollback()` membatalkan, dan destruktor otomatis rollback bila transaksi masih aktif — sesuai `src/db/Transaction.cpp:11-19` (destruktor selalu `ROLLBACK`, `commit()` eksplisit di `:21-27`). Kutipan lama "commit saat destruktor normal" sudah tidak ada di dokumen; temuan ini ditutup.
- **F7 — SELESAI (DIPERBAIKI, compile-checked, belum runtime).** `src/main.cpp:152` memakai `InputValidator::searchMode(mode, "Mode pencarian")`; `src/util/InputValidator.cpp:127-132` meneruskan ke `choice(value, field, {"linear", "binary"})` sehingga `BINARY`/`binaryx` ditolak, bukan silent linear. `tests/test_cli_args.cpp:58-59` menguji penolakan keduanya. Baris `src/main.cpp:144-146` pada entri lama sudah tidak relevan.
- **F10 — SELESAI (DIPERBAIKI, compile-checked, belum runtime).** `src/db/Database.cpp:615-637`: `executeScriptFile()` mencatat `startedOutsideTransaction` via `sqlite3_get_autocommit()` dan memanggil `rollbackIfActive()` di blok `catch (...)` sebelum melempar ulang, tanpa menutupi error asli. Regression test di `tests/test_db.cpp:344+` menulis script `BEGIN…INSERT…INVALID SQL`, mengharapkan `DbError`, lalu memastikan mahasiswa tidak tersisa dan `integrity_check == "ok"`. Komentar test dikoreksi dari F8 ke F10 pada 2026-12-13 (logika tidak diubah). Syntax-only GCC 4.9.2 C++14 exit 0; eksekusi test tetap diblokir WDAC.
- **F4 — SELESAI (DOKUMEN DISINKRONKAN 2026-12-13).** `docs/03_pseudocode.md:171-187` dan `docs/04_flowcharts.md:86-112` tidak lagi menyebut `sia.restore.tmp`, swap file, atau buka ulang. Keduanya kini menggambarkan alur nyata `Database::restoreFrom()` (`src/db/Database.cpp:693-758`): tolak identitas `Same`/`Unknown`, cek keberadaan file, validasi di koneksi readonly `check` (integrity + 3 tabel) dalam scope tertutup, lalu backup API `source → db_aktif` secara langsung. `docs/01_architecture.md:119-126` sudah benar sebelumnya dan tidak diubah.
- **Verifikasi bersama:** `git diff --check` exit 0. Tidak ada source/SQL/Makefile/test yang diubah pada sinkronisasi dokumentasi ini, kecuali koreksi komentar F10 di `tests/test_db.cpp` pada Kelompok A. Status runtime N1–N5 tetap **NOT TESTED** karena WDAC.

**Definisi kategori:**
- **PASS** — terbukti benar dari kode/dokumen atau dari pemeriksaan yang benar-benar dijalankan (mis. schema via Python).
- **FAIL** — defek terkonfirmasi: perilaku bertentangan dengan spesifikasi/dokumen, atau operasi berisiko dibolehkan tanpa guard.
- **WARNING** — risiko nyata pada edge case/beban lain, atau area berisiko yang belum teruji; bukan kegagalan pada jalur normal.
- **NOT TESTED** — tidak bisa dibuktikan di mesin ini karena WDAC.

---

## 1. PASS

**P1 — Struktur proyek lengkap dan konsisten.** `include/` 14 `.hpp`, `src/` 11 `.cpp`, `tests/` 3 `.cpp` + `test_common.hpp`, `docs/` 7 file, `sql/` 2 file. `src/algorithms/` kosong karena Search/Sort adalah template header-only — sesuai desain. Ref: struktur folder; `include/algorithms/Search.hpp`, `include/algorithms/Sort.hpp`.

**P2 — SQLite.version dan integritas vendored benar.** Amalgamation 3.55.0, hash SHA3-256 cocok dengan nilai resmi sqlite.org. Ref: `third_party/sqlite/sqlite-amalgamation-3550000/sqlite3.h:149`; `docs/00_environment_audit.md:31`.

**P3 — Schema ↔ repository konsisten.** `mahasiswa` 6 kolom → indeks 0–5; `mata_kuliah` 5 kolom → 0–4; `nilai` 5 kolom → 0–4; JOIN `GradeDetail` 9 kolom → 0–8. Tidak ada salah bind/indeks/tipe. Ref: `sql/schema.sql:10-42`; `src/repository/StudentRepository.cpp:10-101`; `src/repository/CourseRepository.cpp:10-86`; `src/repository/GradeRepository.cpp:13-119`.

**P4 — Prepared statements dipakai di semua repositori; tidak ada SQL injection.** Semua SQL adalah literal/konkatenasi konstan; setiap nilai user lewat `bind*`; `rawHasTable` juga meng-bind nama tabel. Ref: `src/db/Statement.cpp:41-56`; `src/db/Database.cpp:33-50`; seluruh `src/repository/*.cpp`.

**P5 — Manajemen memori/RAII benar.** `Statement::~Statement()` memanggil `sqlite3_finalize` di semua jalur; `sqlite3_prepare_v2` menggagalkan konstruktor tanpa leak; `Database::~Database()` menutup koneksi; error string `sqlite3_exec` dibebaskan. Ref: `src/db/Statement.cpp:11-24`; `src/db/Database.cpp:124-144`.

**P6 — Constraint database berfungsi.** FK diaktifkan per koneksi; PK AUTOINCREMENT, CHECK, UNIQUE, UNIQUE komposit dan 4 index sesuai schema. Ref: `src/db/Database.cpp:590`; `sql/schema.sql:10-49`; verifikasi Python SQLite di `docs/05_testing.md:51`.

**P7 — Algoritma manual benar secara statis.** Bound bubble/selection aman untuk empty/single; early-exit benar; merge `left+(right-left)/2` overflow-safe dan stabil; binary search menangani empty/awal/akhir/tengah/miss. Prasyarat terurut dipenuhi pemanggil. Ref: `include/algorithms/Sort.hpp:12-97`; `include/algorithms/Search.hpp:11-39`; `src/service/AcademicService.cpp:201-221`.

**P8 — Analitik inti benar untuk data normal.** `averageOf` menangani empty; `distribute` memakai `predikatFromNilai` sebagai sumber tunggal; ranking competition dan group by mahasiswa/MK benar. Ref: `src/analytics/Analytics.cpp:29-150`; `src/models/Grade.cpp:6-20`.

**P9 — Validasi parsing dasar dan error handling benar.** `stoi`/`stod` cek konsumsi penuh, overflow, NaN/Inf; `parseId` cek `stoll`; urutan catch `ValidationError` → `DbError` → `std::exception` benar. Ref: `src/util/InputValidator.cpp:46-127`; `src/main.cpp:31-43,316-322`.

**P10 — Build compile+link bersih.** Clean rebuild `all` dan `tests` exit 0, tanpa error/warning; perbaikan `CC=gcc` sudah terpasang. Ref: `Makefile:6,13,42-63`; `build.ps1:31-33`. (Ini bukti kompilasi, **bukan** eksekusi.)

**P11 — Dokumentasi runtime jujur.** Tidak ada klaim bahwa test binary/CLI berhasil dijalankan; semua ditandai belum diuji karena WDAC. Ref: `docs/05_testing.md:51-59`; `docs/09_status.md:16-35`; `README.md:148`.

**P12 — Flag compiler ketat tidak mengungkap bug konversi.** Tidak ada `-Wconversion`/`-Wsign-conversion` berbahaya; hanya makro `SQLITE_TRANSIENT` dan shadowing parameter (kosmetik). Ref: pemeriksaan flag ketat pada sesi sebelumnya.

> Catatan: verifikasi schema via Python SQLite (`docs/05_testing.md:51`) adalah **pengujian SQL**, bukan runtime aplikasi C++. Status runtime C++ tetap **NOT TESTED**.

---

## 2. FAIL

**F1 — SELESAI (DIPERBAIKI 2026-12-13; temuan awal: perubahan header tidak memicu rebuild).** Dulu `Makefile` hanya bergantung pada `%.cpp`, tanpa `-MMD -MP`, sehingga ubah header → "nothing to be done". Status: `Makefile:14-15` kini `-MMD -MP`, `Makefile:18` `-include $(wildcard $(BUILD)/*.d)`. Bukti: `tests/test_build_deps.ps1` PASS; rincian di §0.4.

**F2 — SELESAI (DIPERBAIKI 2026-12-13; temuan awal: argumen posisional CLI diabaikan).** Dulu handler membaca aksi lalu langsung `parseId(prompt(...))`, token setelah aksi dibuang (`mahasiswa hapus 5` menanyakan ID lagi; `backup cadangan.db` menanyakan file lagi). Status: `readIdArg` (`src/main.cpp:32`) + `ensureNoExtra` (`:40`) dipakai di semua handler, termasuk `backup`/`restore` (`:306-323`). Compile-checked; runtime belum diuji (WDAC). Rincian di §0.4.

**F3 — SELESAI (DIPERBAIKI/DITINJAU ULANG 2026-12-11).** `src/db/Database.cpp` dulu tidak menolak `backupTo(db.path())`/`restoreFrom(db.path())`. **Status:** `samePhysicalFile()` diganti dengan hasil tri-state `FileComparison{Different, Same, Unknown}`. `CreateFileA`/`GetFileInformationByHandle` yang gagal menghasilkan `Unknown`, dan `requireDifferentDatabaseFile()` menggagalkan operasi dengan `DbError` — kegagalan inspeksi tidak lagi diubah menjadi `Different`. Path absolut ternormalisasi dibandingkan lebih dulu; identitas fisik Windows dari `BY_HANDLE_FILE_INFORMATION` (volume serial + file index) mendeteksi hard link dan alias path; symlink mengikuti target yang dibuka `CreateFileA`. **Portabilitas:** pada Linux/macOS identitas diperiksa dengan `stat()` (`st_dev` + `st_ino`), juga mengikuti symlink; kegagalan `stat()` menghasilkan `Unknown` (fail-closed), bukan `Different`. Bila file tujuan belum ada, identitas tidak disimpulkan `Different` hanya karena `stat`/`CreateFileA` gagal: pada Windows error diambil segera setelah `CreateFileA` dan fallback hanya untuk `ERROR_FILE_NOT_FOUND`/`ERROR_PATH_NOT_FOUND`, error lain `Unknown`; pada POSIX `errno` diperiksa dan `lstat()` membedakan symlink rusak (entri ada → `Unknown`) dari path yang sungguh belum ada (`ENOENT`/`ENOTDIR`). Induk path diverifikasi (`stat` pada POSIX, handle direktori pada Windows) dan komponen nama dibandingkan; kegagalan pemeriksaan induk tetap `Unknown`. Pemisahan path Windows juga memperlakukan `c:/file` sebagai induk `c:/`, bukan `c:`. Backup ke file baru dengan demikian didukung di kedua platform tanpa melemahkan fail-closed. Semantik `Same`/`Different`/`Unknown` identik di semua platform. `":memory:"`/path kosong tetap tidak beridentitas file dan diperlakukan `Different`, sesuai koneksi in-memory anonim; mode URI SQLite tidak diaktifkan. **Revisi penting:** komentar lama yang mengklaim handle dipertahankan sampai operasi SQLite selesai sudah dibuang — `FileHandle` hanya hidup sampai `compareDatabaseFile()` kembali, dan `FILE_SHARE_DELETE` memang memungkinkan path direname/dibuat ulang selagi handle terbuka. **Jadi TOCTOU belum tereliminasi** dan tidak diklaim demikian. `ConnectionGuard` + `BackupGuard` (RAII, GCC 4.9.2/C++14) kini melakukan cleanup otomatis: `sqlite3_backup_finish()` dipanggil dan `sqlite3_close()` dipanggil untuk `dst`/`src`/`check` pada jalur normal maupun exception, dengan destruktor yang tidak menimpa exception asli. Namun keberhasilan `sqlite3_close()` bergantung pada tidak adanya statement atau resource SQLite lain yang masih aktif pada koneksi tersebut; return code kini dicatat di `closeRc()` tanpa melempar dari destruktor, dan tidak diklaim bahwa penutupan selalu berhasil. Konstruktor `Database` menutup `db_` bila `applyPragmas()` melempar (destruktor tidak dipanggil saat konstruksi gagal). Error `restoreFrom()` kini membaca pesan dari `db_` (tujuan) dan kode dari hasil `step`, bukan dari `src`; bila `sqlite3_backup_init()` gagal, pesan dan extended error code juga diambil dari `db_` (SQLite menyimpan error init pada koneksi tujuan). Handle database aktif dibuka dari `activeIdentity` (path absolut saat koneksi dibuka), bukan dari path relatif yang bisa berubah. Koneksi `check` ditutup dalam scope RAII eksplisit sebelum `src` dibuka. **Test:** `tests/test_db.cpp` menolak `backupTo`/`restoreFrom` ke `db.path()`, memeriksa kode `SQLITE_MISUSE`, dan memastikan `integrity_check` tetap `ok`; menambah backup ke path baru yang belum ada (`Different` via induk), backup ke file sudah ada (`Different`), dan `Same` via hard link (POSIX)/symlink (Windows) dengan skip eksplisit bila pembuatan link gagal; serta symlink rusak sebagai kandidat backup yang ditolak (skip eksplisit bila symlink tidak tersedia). Tidak ada test `Unknown` terisolasi karena API publik tidak mengekspos pembanding identitas — test hanya membuktikan operasi ditolak dan DB tetap utuh. **Verifikasi:** syntax-only GCC 4.9.2 C++14 exit 0 tanpa warning; `git diff --check` exit 0. **Batasan:** TOCTOU masih ada di kedua platform — file dapat diganti setelah `CreateFileA`/`stat()` dan sebelum SQLite membuka path; tidak diklaim tereliminasi. Perilaku runtime konkurensi dan hard-link/symlink **belum diuji** karena WDAC. Cabang POSIX hanya lolos syntax-only (probe kompilasi dengan `_WIN32` dinonaktifkan), bukan dijalankan pada Linux/macOS.

**F4 — SELESAI (DOKUMEN DISINKRONKAN 2026-12-13; temuan awal: dokumentasi restore bertentangan dengan kode).** Dulu `docs/03_pseudocode.md` dan `docs/04_flowcharts.md` menyebut `sia.restore.tmp`, ganti file, buka ulang. Status: kedua dokumen kini menggambarkan `Database::restoreFrom()` yang nyata — validasi sumber lebih dulu pada koneksi readonly (integrity + tabel wajib), lalu `sqlite3_backup_init(db_, "main", src, "main")` langsung ke DB aktif, tanpa tmp/swap/reopen. `docs/01_architecture.md` sudah benar. Rincian di §0.4.

**F5 — SELESAI (DOKUMEN SESUAI KODE 2026-12-13; temuan awal: dokumentasi transaksi terbalik).** Dulu `docs/01_architecture.md` menyatakan "commit saat destruktor normal", padahal `src/db/Transaction.cpp:11-19` selalu `ROLLBACK` di destruktor jika masih aktif dan `commit()` eksplisit di `:21-27`. Status: `docs/01_architecture.md:116` kini menyatakan destruktor otomatis rollback, commit/rollback eksplisit — sesuai kode. Tidak ada perubahan source. Rincian di §0.4.

**F6 — SELESAI (DIPERBAIKI 2026-12-11).** Temuan awal menyebut service membuang hasil trim; pada baseline yang diperiksa `validateStudentFields()` sudah menetapkan hasil `InputValidator::text()` yang trim ke `nim`, `nama`, `jenisKelamin`, `tanggalLahir`, dan `programStudi`, sehingga field mahasiswa memang tersimpan trim. Celah residual ada di `validateGrade()`: `text(nim)`/`text(kode)` dipanggil tanpa memakai hasilnya, sehingga `" 123 "` gagal menemukan NIM tersimpan `"123"`. **Status:** `validateGrade()` kini memakai `trimmedNim`/`trimmedKode` untuk `findByNim`/`findByKode` dan pesan error. `InputValidator` dan API publik tidak diubah. **Test:** `tests/test_db.cpp` menambah check field mahasiswa tersimpan trim, `findStudentByNim("20238889")` menemukan data, dan `addGrade("  20238889  ", "  IF888  ", ...)` berhasil. **Verifikasi:** syntax-only GCC 4.9.2 C++14 exit 0 tanpa warning. **Runtime belum diuji** (WDAC).

**F7 — SELESAI (DIPERBAIKI 2026-12-13; temuan awal: mode pencarian salah ketik diam-diam jadi linear).** Dulu `useBinary = mode == "binary"` sehingga `BINARY`/`binaryx` silently memakai linear search. Status: `src/main.cpp:152` memakai `InputValidator::searchMode()` → `choice(..., {"linear","binary"})`; `tests/test_cli_args.cpp:58-59` menguji penolakan `BINARY`/`binaryx`. Compile-checked; runtime belum diuji (WDAC). Rincian di §0.4.

**F8 — SELESAI (DIPERBAIKI 2026-12-09).** `sql/seed.sql:24-34` dulu merujuk `mahasiswa_id=1..8`, `mata_kuliah_id=1..5`. Di DB yang sudah berisi data, ID bergeser sehingga nilai menempel ke mahasiswa salah; jika ID 1 sudah dihapus, FK gagal dan seluruh transaksi seed batal. **Status:** ID literal diganti pemetaan NIM dan kode mata kuliah, seluruh seed atomic dalam satu transaksi, dan kegagalan referensi membatalkan semua perubahan — rincian bukti di §0.2.

**F9 — SELESAI (DIPERBAIKI 2026-12-09, dokumentasi).** `docs/01_architecture.md` dulu menulis `findByCode` (nyata `findByKode` di `include/repository/CourseRepository.hpp:24`, kini `docs/01:106`); `docs/01:100-109` tabel fase masih ⬜; `docs/03_pseudocode.md:98` `addGrade(mahasiswaId,…)` padahal API terima NIM/kode; `docs/03:168` `backup_step(...,100)` padahal kode `-1`; `docs/04_flowcharts.md:14-15` memakai perintah `cari`/`urut` yang tidak ada di CLI; `docs/09_status.md:32` mengklaim `docs/00`–`09` padahal hanya 7 file; `docs/02_database_design.md:49` CHECK tanggal lahir keliru. **Status:** ketujuh poin diperbaiki pada 5 file dokumentasi dan diverifikasi ulang terhadap source — rincian di §0.3. Tidak ada bug runtime yang diperbaiki.

**F10 — SELESAI (DIPERBAIKI 2026-12-13; temuan awal: script SQL gagal meninggalkan transaksi terbuka).** Dulu `sqlite3_exec` menjalankan seluruh file tanpa rollback bila statement di tengah `BEGIN…COMMIT` gagal. Status: `Database::executeScriptFile()` (`src/db/Database.cpp:615-637`) memanggil `rollbackIfActive()` di `catch (...)` hanya bila transaksi dimulai di luar fungsi, lalu melempar ulang error asli. Regression test di `tests/test_db.cpp:344+` (label dikoreksi F8 → F10) menulis script gagal, mengharapkan `DbError`, dan memastikan rollback + `integrity_check == "ok"`. Syntax-only GCC 4.9.2 C++14 exit 0; runtime belum diuji (WDAC). Rincian di §0.4.

---

## 3. WARNING

**W1 — Validasi backup tidak memeriksa FK dan versi schema.** `src/db/Database.cpp:187-204`: hanya `PRAGMA integrity_check` + nama 3 tabel. `integrity_check` tidak mengecek foreign key; backup dengan orphan atau schema lama (tanpa `program_studi`) lolos, lalu JOIN di `src/repository/GradeRepository.cpp:13-18` menyembunyikan baris dan repository error.

**W2 — Restore gagal tidak jelas saat transaksi/statement aktif.** `src/db/Database.cpp:207`; `src/db/Transaction.cpp:6-9`. `sqlite3_backup_init` menolak transaksi aktif; pesan "database is locked" menyembunyikan sebab. Perlu cek `sqlite3_get_autocommit()`.

**W3 — Tidak ada retry `SQLITE_BUSY`/`LOCKED`.** `src/db/Database.cpp:158,168-174,206,214-220`: koneksi backup tidak diberi `busy_timeout`, dan kode retryable dianggap fatal. Backup bisa gagal sporadis saat ada penulis lain.

**W4 — SELESAI (DIPERBAIKI 2026-12-09).** `src/util/InputValidator.cpp` (dulu `:101-114`, kini `:134-149`) sebelumnya hanya memeriksa format `YYYY-MM-DD` + bulan 1–12 + hari 1–31, sehingga `2023-02-29` dan `2023-04-31` diterima; `date()` SQLite menormalkannya sehingga CHECK di `sql/schema.sql:15` juga tidak menolak. **Status:** `InputValidator::date()` kini memvalidasi kalender Gregorian — tahun, bulan, dan hari diparse; jumlah hari per bulan dari tabel 12 bulan; tahun kabisat mengikuti aturan habis dibagi 400, bukan habis dibagi 100, atau habis dibagi 4; tanggal mustahil ditolak dengan `ValidationError("<field> bukan tanggal yang valid")`. Signature, perilaku string kosong, dan API publik tidak berubah (`include/util/InputValidator.hpp` tidak disentuh); tidak ada batas tahun arbitrer — rentang `0..9999` hanya mengikuti format 4 digit `YYYY`. **Test:** `tests/test_cli_args.cpp` menambah helper `dateThrows` dan 15 `SIA_CHECK`: `2005-03-12`, `2024-02-29`, `2000-02-29`, dan `2023-04-30` diterima; `1900-02-29`, `2023-02-29`, `2023-02-30`, `2023-02-31`, `2023-04-31`, `2023-06-31`, `2023-13-01`, `2023-01-32`, `2023-1-5`, dan `31-02-2023` ditolak; string kosong tetap diterima. **Verifikasi:** `-fsyntax-only` (`g++ 4.9.2`, `-std=c++1y -Wall -Wextra -Wpedantic -Iinclude -Itests`) pada kedua file exit 0; ini hanya bukti kompilasi sintaks, **bukan** bukti test runtime berhasil. **Runtime aplikasi dan test binary tetap BELUM DIUJI** karena WDAC; test baru belum dieksekusi. **Schema SQLite tidak diubah** dan tetap tidak memvalidasi kalender — validasi kalender kini berada di lapisan aplikasi (`InputValidator::date()`), sehingga input SQL langsung di luar aplikasi masih bisa menyimpan tanggal mustahil.

**W5 — SELESAI (DIPERBAIKI 2026-12-09).** `src/service/AcademicService.cpp` (dulu `:47`, kini `validateGrade` di `:47-62`) sebelumnya memvalidasi `nilaiAngka` lewat `InputValidator::real(std::to_string(nilaiAngka), …)`: `100.0000001` dibulatkan menjadi `"100.000000"` sehingga lolos validasi aplikasi lalu ditolak CHECK database sebagai `DbError`, bukan `ValidationError`; CLI tidak terkena karena memvalidasi string asli di `src/main.cpp:210-211`. **Status:** `validateGrade()` kini memeriksa `double` langsung — `if (!std::isfinite(nilaiAngka) || nilaiAngka < 0.0 || nilaiAngka > 100.0)` melempar `ValidationError("Nilai harus antara 0 dan 100")` (`:52-54`); tidak ada lagi `std::to_string(nilaiAngka)`; batas 0.0 dan 100.0 inklusif; NaN dan infinity ditolak. `addGrade()` (`:148`) dan `updateGrade()` (`:165`) memakai fungsi yang sama, dan pengecekan nilai berjalan sebelum penulisan repository (`grades_.insert`/`grades_.update`). `#include <cmath>` ditambahkan; signature/API publik, `InputValidator::real()`, dan schema tidak berubah. **Test:** `tests/test_db.cpp` menambah helper `addGradeThrowsValidation` yang membedakan `ValidationError` dari `DbError`, plus test service-level: `0.0`, `100.0`, dan `87.5` diterima dengan ID valid (tahun akademik berbeda agar tidak melanggar `UNIQUE(mahasiswa_id, mata_kuliah_id, tahun_akademik)`); `100.0000001`, `-0.0000001`, `101.0`, `-1.0`, NaN, `+infinity`, dan `-infinity` ditolak sebagai `ValidationError`. **Verifikasi:** `-fsyntax-only` dengan GCC 4.9.2 mode C++14 (`-std=c++1y -Wall -Wextra -Wpedantic -Iinclude -Ithird_party/sqlite/sqlite-amalgamation-3550000 -Itests`) pada `src/service/AcademicService.cpp` dan `tests/test_db.cpp` exit 0 tanpa warning; ini hanya bukti kompilasi sintaks, **bukan** bukti test runtime berhasil. **Runtime aplikasi dan test binary tetap BELUM DIUJI** karena keterbatasan Windows Code Integrity (WDAC); test baru belum dieksekusi. **Catatan non-blocking:** `updateGrade()` belum memiliki test langsung — logika validasinya tercakup lewat `addGrade()` karena memakai `validateGrade()` yang sama, tetapi jalur update belum diuji end-to-end.

**W6 — SELESAI (DIPERBAIKI 2026-12-11).** `src/analytics/Analytics.cpp` dulu memakai `!=`/`<` eksak untuk tie ranking; `[0.1,0.2]` → `0.15000000000000002` dan `[0.15]` → `0.15` dianggap berbeda. **Status:** comparator `mergeSort` tidak diubah (tetap rata-rata menurun lalu NIM menaik, tanpa epsilon sehingga strict weak ordering terjaga). Penentuan peringkat setelah sorting kini memakai toleransi absolut `1e-9` dan membandingkan terhadap `referenceAverage` (rata-rata pertama kelompok), bukan baris sebelumnya, sehingga tidak ada efek chaining; competition ranking `1, 1, 3` dipertahankan dan nilai `average` tidak dibulatkan. `#include <cmath>` ditambahkan. **Test:** `tests/test_analytics.cpp` menambah kasus tie pecahan, urutan NIM, selisih `2e-9` yang bukan tie, dan anti-chaining `0.8e-9`/`1.6e-9`; test ranking lama tetap ada. **Verifikasi:** syntax-only GCC 4.9.2 C++14 exit 0 tanpa warning. **Runtime belum diuji** (WDAC).

**W7 — SELESAI (DITAMBAH 2026-12-11).** **Status:** `tests/test_algorithms.cpp` menambah test kunci duplikat untuk stabilitas (bubble dan merge stabil, selection hanya terurut). `tests/test_analytics.cpp` menambah tie-order NIM, boundary predikat 70/69.9999/55/54.9999/40 serta `bobotFromPredikat` A–E dan `"?"`; pengindeksan `ranks` kini dilindungi `size() != 3` dengan early-return. `tests/test_db.cpp` menambah `Transaction` commit/rollback, `update()/remove()` false untuk ID tidak ada, dan penolakan restore file tidak ada. Disclaimer tetap berlaku: eksekusi test suite terblokir WDAC, sehingga penambahan test **belum dibuktikan lulus secara runtime**.

**W8 — `build.ps1` bisa salah memilih compiler/make.** `build.ps1:16-18,26-31`: tidak meneruskan `CXX` ke make, fallback hanya cocok untuk versi `4.9.`, dan hanya mencari `mingw32-make`. Dengan `CXX=clang++` di environment, versi g++ dipakai untuk memutuskan `-std` sementara make memakai compiler lain.

**W9 — Rollback gagal ditelan; transaksi tidak punya nesting guard.** `src/db/Transaction.cpp:11-19`: `catch (...)` membuang kegagalan `ROLLBACK`, `active_` tetap true, transaksi berikutnya gagal "cannot start a transaction within a transaction". `Transaction` juga belum dipakai CLI sama sekali.

**W10 — Indeks searching bertipe `int`.** `include/algorithms/Search.hpp:15,25` dan `src/analytics/Analytics.cpp:103`: `static_cast<int>(size)` meluap untuk > `INT_MAX` elemen. Tidak relevan pada skala SIA, tapi merusak sifat library generik.

**W11 — Sentinel grouping rapuh.** `src/analytics/Analytics.cpp:63,70,116,123`: memakai `details.size()` sebagai penanda "tidak ketemu". Saat ini aman (grup selalu lebih kecil), tapi refactor kecil bisa menyebabkan indeks di luar batas.

**W12 — Kode mati/redundan.** `src/models/Grade.cpp:22-36` (`bobotFromPredikat` tidak dipanggil); `src/analytics/Analytics.cpp:88-90,140-142` ternary `count>0` yang tidak mungkin false; `src/service/AcademicService.cpp:201-207` mengurutkan ulang hasil yang sudah `ORDER BY nim`.

**W13 — Portabilitas dan kebersihan minor.** `Makefile:48,63` bergantung PowerShell sehingga `make` gagal di POSIX; `src/main.cpp:259` menerima `argc>2`; error CLI ke `stdout` (`src/main.cpp:316-321`); `sql/schema.sql:36` CHECK tahun hanya panjang (`"abcdefghi"` lolos); sisa folder `build/audit_probe/` sudah dibersihkan pada sesi sebelumnya.

---

## 4. NOT TESTED

**N1 — `build/test_algorithms.exe` belum dijalankan.** Diblokir WDAC. Kompilasi dan link berhasil; hasil assert tidak diketahui. Ref: `docs/05_testing.md:55`.

**N2 — `build/test_analytics.exe` belum dijalankan.** Sama; termasuk kasus ranking tie dan distribusi. Ref: `docs/05_testing.md:56`.

**N3 — `build/test_db.exe` belum dijalankan.** Sama; CRUD, FK, cascade, backup/restore belum terbukti runtime. Ref: `docs/05_testing.md:57`.

**N4 — `build/sia.exe` (CLI end-to-end) belum dijalankan.** Alur `schema → seed → CRUD → search/sort → analitik → backup/restore` belum diverifikasi. Ref: `docs/09_status.md:20-33`.

**N5 — Perilaku runtime backup/restore di bawah konkurensi dan file rusak belum diuji.** Termasuk kasus F3, W1–W3, dan `SQLITE_BUSY` retry. Tidak ada eksekusi yang bisa dilakukan di mesin ini.

**Status runtime tidak diubah:** semua item di atas tetap **belum diuji**. Verifikasi Python SQLite (`docs/05_testing.md:51`) hanya membuktikan DDL/constraint SQL, bukan aplikasi C++.

---

## 5. Kesimpulan

- **PASS:** 12 temuan positif; fondasi kode (schema, prepared statement, RAII, algoritma manual) sehat secara statis.
- **FAIL:** 10 defek pada audit awal. Status terkini: **F1, F2, F3, F4, F5, F6, F7, F8, F9, F10 — SELURUHNYA SELESAI** (§0.1–§0.4). Prioritas awal F1→F5 tidak lagi relevan.
- **Catatan status:** F3 (§0.1/entri), F6, F8 (§0.2), F9 (§0.3), dan F1/F2/F4/F5/F7/F10 (§0.4) sudah diperbaiki atau disinkronkan. Setiap klaim "SELESAI" memiliki bukti kode/dokumen; perbaikan yang hanya compile-checked tidak diklaim lolos runtime.
- **WARNING:** W4, W5, W6, W7 selesai (§ entri masing-masing); **W1, W2, W3, W8, W9, W10, W11, W12, W13 tetap terbuka** sesuai bukti aktual — tidak dihapus dan tidak diubah statusnya.
- **NOT TESTED:** N1–N5 tetap **NOT TESTED**; WDAC masih memblokir eksekusi `.exe`. Syntax-check dan verifikasi Python SQLite bukan bukti runtime aplikasi C++.

**Verdict:** Seluruh temuan FAIL (F1–F10) sudah tertutup di level kode/dokumen, dan W4–W7 sudah ditangani. Yang tersisa adalah 9 WARNING terbuka (W1–W3, W8–W13) dan verifikasi runtime N1–N5. Jalankan `make run-tests` dan CLI hanya di mesin yang mengizinkan eksekusi; ubah status runtime di `docs/09_status.md` **hanya setelah** tes benar-benar dijalankan dan lolos.

**Tidak diubah oleh sinkronisasi ini:** source code, SQL, `Makefile`, dan `build.ps1` (kecuali koreksi komentar F10 di `tests/test_db.cpp` pada Kelompok A). Status runtime tidak diubah. Tidak ada commit/push.

