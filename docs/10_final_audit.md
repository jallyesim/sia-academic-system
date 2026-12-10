# Audit Final Proyek SIA — PASS / WARNING / FAIL / NOT TESTED

Tanggal: 2026-12-08
Ruang lingkup: seluruh `direktori root repository`
Metode: audit statis (baca source, SQL, docs, build config) + verifikasi schema dengan Python SQLite. **Tidak ada `.exe`/`.DLL` yang dijalankan** — WDAC masih memblokir eksekusi.

## 0. Catatan proses

- Hasil **keempat auditor paralel sebelumnya masih tersedia** di sesi ini (DB, algoritma/analytics, CLI/build, struktur/dokumentasi). Audit **tidak diulang dari nol**; temuan mereka dikumpulkan lalu diverifikasi langsung terhadap source pada sesi ini.
- Pemeriksaan compiler dengan flag ketat (`-Wshadow -Wconversion -Wsign-conversion -Wformat=2 -Wcast-qual -Wold-style-cast`) sudah dilakukan sebelumnya; hanya peringatan kosmetik (makro `SQLITE_TRANSIENT` dari header SQLite dan shadowing nama parameter).
- Laporan di path ini ternyata **sudah ada** dari sesi sebelumnya. File tersebut **ditimpa** agar sesuai format kategori yang diminta. **Tidak ada source code, Makefile, atau status runtime yang diubah oleh audit ini.**

### 0.1 Status remediasi Phase 1 (2026-12-09)

- **F1 — DIPERBAIKI.** `Makefile` kini memakai `-MMD -MP` dan `-include $(wildcard $(BUILD)/*.d)`. Bukti: `tests/test_build_deps.ps1` → PASS (ubah header memicu rebuild objek, `.d` terbentuk). Clean rebuild tetap exit 0.
- **F2 — DIPERBAIKI (compile-checked, belum runtime).** `src/main.cpp` mengonsumsi token posisional ID/path lebih dulu, meminta input hanya bila token tidak ada, dan menolak token sisa/salah format lewat `InputValidator::id`, `InputValidator::searchMode`, dan `ensureNoExtra`. Test baru `tests/test_cli_args.cpp` ter-compile; eksekusinya masih diblokir WDAC.
- F3–F10 dan W1–W13 **belum disentuh** pada fase ini.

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
  - `docs/01_architecture.md` — `findByCode` → `findByKode` (baris 74); tabel fase 2–7 diisi ulang dan dipecah menjadi kolom **Implementasi** vs **Runtime** (baris 96–107).
  - `docs/03_pseudocode.md` — §6 diganti alur nyata `AcademicService.addGrade(nim, kode, nilaiAngka, tahun)` → resolve NIM/kode via `findByNim`/`findByKode` → `GradeRepository.insert(grade)`; `sqlite3_backup_step(bak, 100)` → `sqlite3_backup_step(bak, -1)` (baris 168).
  - `docs/04_flowcharts.md` — label `cari`/`urut` diganti `mahasiswa cari` / `mahasiswa lihat` (baris 14–15).
  - `docs/09_status.md` — klaim `docs/00`–`docs/09` diganti daftar nyata 8 file: `00`–`05`, `09_status.md`, `10_final_audit.md` (baris 32).
  - `docs/02_database_design.md` — CHECK tanggal lahir ditulis identik dengan `sql/schema.sql:15`: `CHECK (tanggal_lahir IS NULL OR date(tanggal_lahir) IS NOT NULL)`, plus catatan bahwa `date()` menormalkan tanggal kalender yang tidak ada (baris 49).
- **Verifikasi:** nama API dokumen dicocokkan ulang dengan header/source (`CourseRepository::findByKode` di `include/repository/CourseRepository.hpp:24`; `StudentRepository::findByNim` di `:24`; `GradeRepository::insert` di `include/repository/GradeRepository.hpp:18`; `AcademicService::addGrade` di `include/service/AcademicService.hpp:42`, implementasi `src/service/AcademicService.cpp:141-152`); nilai `-1` pada backup dicocokkan dengan `src/db/Database.cpp:236,286`; perintah flowchart dicocokkan dengan `src/main.cpp:54,139-155,293-330`; daftar dokumen dicocokkan dengan isi folder `docs/`; CHECK tanggal dicocokkan dengan `sql/schema.sql:15`. Tidak ada string lama yang tersisa di kelima file (selain kutipan historis F9 di laporan ini).
- **Bukan perbaikan bug runtime.** F9 adalah drift dokumentasi: tidak ada perilaku aplikasi yang berubah, tidak ada `.exe`/test suite/CLI yang dijalankan, dan tidak ada klaim runtime baru. Kolom Runtime pada `docs/01` dan status di `docs/09` tetap ⚠️ "belum diuji"; status runtime C++ tetap **NOT TESTED** sesuai §4.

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

**P6 — Constraint database berfungsi.** FK diaktifkan per koneksi; PK AUTOINCREMENT, CHECK, UNIQUE, UNIQUE komposit dan 4 index sesuai schema. Ref: `src/db/Database.cpp:113`; `sql/schema.sql:10-49`; verifikasi Python SQLite di `docs/05_testing.md:42`.

**P7 — Algoritma manual benar secara statis.** Bound bubble/selection aman untuk empty/single; early-exit benar; merge `left+(right-left)/2` overflow-safe dan stabil; binary search menangani empty/awal/akhir/tengah/miss. Prasyarat terurut dipenuhi pemanggil. Ref: `include/algorithms/Sort.hpp:12-97`; `include/algorithms/Search.hpp:11-39`; `src/service/AcademicService.cpp:201-221`.

**P8 — Analitik inti benar untuk data normal.** `averageOf` menangani empty; `distribute` memakai `predikatFromNilai` sebagai sumber tunggal; ranking competition dan group by mahasiswa/MK benar. Ref: `src/analytics/Analytics.cpp:29-150`; `src/models/Grade.cpp:6-20`.

**P9 — Validasi parsing dasar dan error handling benar.** `stoi`/`stod` cek konsumsi penuh, overflow, NaN/Inf; `parseId` cek `stoll`; urutan catch `ValidationError` → `DbError` → `std::exception` benar. Ref: `src/util/InputValidator.cpp:46-127`; `src/main.cpp:31-43,316-322`.

**P10 — Build compile+link bersih.** Clean rebuild `all` dan `tests` exit 0, tanpa error/warning; perbaikan `CC=gcc` sudah terpasang. Ref: `Makefile:6,13,42-63`; `build.ps1:31-33`. (Ini bukti kompilasi, **bukan** eksekusi.)

**P11 — Dokumentasi runtime jujur.** Tidak ada klaim bahwa test binary/CLI berhasil dijalankan; semua ditandai belum diuji karena WDAC. Ref: `docs/05_testing.md:45-48`; `docs/09_status.md:20-33`; `README.md:69`.

**P12 — Flag compiler ketat tidak mengungkap bug konversi.** Tidak ada `-Wconversion`/`-Wsign-conversion` berbahaya; hanya makro `SQLITE_TRANSIENT` dan shadowing parameter (kosmetik). Ref: pemeriksaan flag ketat pada sesi sebelumnya.

> Catatan: verifikasi schema via Python SQLite (`docs/05_testing.md:42`) adalah **pengujian SQL**, bukan runtime aplikasi C++. Status runtime C++ tetap **NOT TESTED**.

---

## 2. FAIL

**F1 — Perubahan header tidak memicu rebuild.** `Makefile:13,50-51`: aturan objek hanya bergantung pada `%.cpp`, tanpa `-MMD -MP`. Ubah `include/util/InputValidator.hpp` lalu `make` → "nothing to be done", binary tetap lama. Dampak: perbaikan bisa diverifikasi dengan binary stale.

**F2 — Argumen posisional CLI diabaikan.** `src/main.cpp:117-118,129-130,163-164,179-180,194-195,212-213,291-305`: handler membaca aksi lalu langsung `parseId(prompt(...))`, token setelah aksi dibuang. `mahasiswa hapus 5` menanyakan ID lagi; `backup cadangan.db` menanyakan file lagi. Salah ketik di prompt bisa menargetkan record lain.

**F3 — Backup/restore tidak menolak file yang sama dengan DB aktif.** `src/db/Database.cpp:156-178,180-224`: `backupTo(db.path())`/`restoreFrom(db.path())` membuka koneksi kedua ke file yang sama. SQLite hanya menolak *connection pointer* identik, bukan file identik; halaman dari koneksi WAL ditulis ke tujuan rollback-journal → `SQLITE_BUSY`/`SQLITE_LOCKED` atau DB tidak konsisten. **Konsekuensi runtime belum diuji**, tetapi guard memang tidak ada.

**F4 — Dokumentasi restore bertentangan dengan kode.** `docs/01_architecture.md:91-92`, `docs/03_pseudocode.md:159-166`, `docs/04_flowcharts.md:90,96-97` menyebut file temporary `sia.restore.tmp`, ganti file, buka ulang. Kode `src/db/Database.cpp:187-224` justru memvalidasi sumber lalu `sqlite3_backup_init(db_, "main", src, "main") langsung ke DB aktif`, tanpa file tmp/reopen.

**F5 — Dokumentasi transaksi terbalik.** `docs/01_architecture.md:84` menyatakan "commit saat destruktor normal". `src/db/Transaction.cpp:11-19`: destruktor **selalu ROLLBACK** jika masih aktif; `commit()` eksplisit di `:21-27`. Pembaca bisa mengira transaksi tersimpan otomatis.

**F6 — Validasi trim, penyimpanan tidak trim.** `src/util/InputValidator.cpp:36-44` mengembalikan nilai trim, tetapi `src/service/AcademicService.cpp:35-39,45-47,49` membuang hasilnya. NIM `" 123 "` lolos `CHECK(length(trim(nim)))` lalu disimpan apa adanya, sehingga `mahasiswa cari 123` tidak menemukan data itu sendiri.

**F7 — Mode pencarian salah ketik diam-diam jadi linear.** `src/main.cpp:144-146`: `useBinary = mode == "binary"`. `BINARY` atau `binaryx` tidak divalidasi dan silently memakai linear search, berbeda dari enum lain yang lewat `choice()`.

**F8 — SELESAI (DIPERBAIKI 2026-12-09).** `sql/seed.sql:24-34` dulu merujuk `mahasiswa_id=1..8`, `mata_kuliah_id=1..5`. Di DB yang sudah berisi data, ID bergeser sehingga nilai menempel ke mahasiswa salah; jika ID 1 sudah dihapus, FK gagal dan seluruh transaksi seed batal. **Status:** ID literal diganti pemetaan NIM dan kode mata kuliah, seluruh seed atomic dalam satu transaksi, dan kegagalan referensi membatalkan semua perubahan — rincian bukti di §0.2.

**F9 — SELESAI (DIPERBAIKI 2026-12-09, dokumentasi).** `docs/01_architecture.md:74` dulu menulis `findByCode` (nyata `findByKode` di `include/repository/CourseRepository.hpp:24`); `docs/01:100-105` tabel fase masih ⬜; `docs/03_pseudocode.md:96` `addGrade(mahasiswaId,…)` padahal API terima NIM/kode; `docs/03:156` `backup_step(...,100)` padahal kode `-1`; `docs/04_flowcharts.md:14-15` memakai perintah `cari`/`urut` yang tidak ada di CLI; `docs/09_status.md:32` mengklaim `docs/00`–`09` padahal hanya 7 file; `docs/02_database_design.md:49` CHECK tanggal lahir keliru. **Status:** ketujuh poin diperbaiki pada 5 file dokumentasi dan diverifikasi ulang terhadap source — rincian di §0.3. Tidak ada bug runtime yang diperbaiki.

**F10 — Script SQL gagal meninggalkan transaksi terbuka.** `src/db/Database.cpp:136-144` menjalankan seluruh file via `sqlite3_exec`. Jika statement di tengah `BEGIN…COMMIT` gagal, `COMMIT` tidak jalan dan tidak ada `ROLLBACK`; transaksi tetap aktif sehingga tulisan berikutnya bisa hilang saat koneksi ditutup.

---

## 3. WARNING

**W1 — Validasi backup tidak memeriksa FK dan versi schema.** `src/db/Database.cpp:187-204`: hanya `PRAGMA integrity_check` + nama 3 tabel. `integrity_check` tidak mengecek foreign key; backup dengan orphan atau schema lama (tanpa `program_studi`) lolos, lalu JOIN di `src/repository/GradeRepository.cpp:13-18` menyembunyikan baris dan repository error.

**W2 — Restore gagal tidak jelas saat transaksi/statement aktif.** `src/db/Database.cpp:207`; `src/db/Transaction.cpp:6-9`. `sqlite3_backup_init` menolak transaksi aktif; pesan "database is locked" menyembunyikan sebab. Perlu cek `sqlite3_get_autocommit()`.

**W3 — Tidak ada retry `SQLITE_BUSY`/`LOCKED`.** `src/db/Database.cpp:158,168-174,206,214-220`: koneksi backup tidak diberi `busy_timeout`, dan kode retryable dianggap fatal. Backup bisa gagal sporadis saat ada penulis lain.

**W4 — SELESAI (DIPERBAIKI 2026-12-09).** `src/util/InputValidator.cpp` (dulu `:101-114`, kini `:134-149`) sebelumnya hanya memeriksa format `YYYY-MM-DD` + bulan 1–12 + hari 1–31, sehingga `2023-02-29` dan `2023-04-31` diterima; `date()` SQLite menormalkannya sehingga CHECK di `sql/schema.sql:15` juga tidak menolak. **Status:** `InputValidator::date()` kini memvalidasi kalender Gregorian — tahun, bulan, dan hari diparse; jumlah hari per bulan dari tabel 12 bulan; tahun kabisat mengikuti aturan habis dibagi 400, bukan habis dibagi 100, atau habis dibagi 4; tanggal mustahil ditolak dengan `ValidationError("<field> bukan tanggal yang valid")`. Signature, perilaku string kosong, dan API publik tidak berubah (`include/util/InputValidator.hpp` tidak disentuh); tidak ada batas tahun arbitrer — rentang `0..9999` hanya mengikuti format 4 digit `YYYY`. **Test:** `tests/test_cli_args.cpp` menambah helper `dateThrows` dan 15 `SIA_CHECK`: `2005-03-12`, `2024-02-29`, `2000-02-29`, dan `2023-04-30` diterima; `1900-02-29`, `2023-02-29`, `2023-02-30`, `2023-02-31`, `2023-04-31`, `2023-06-31`, `2023-13-01`, `2023-01-32`, `2023-1-5`, dan `31-02-2023` ditolak; string kosong tetap diterima. **Verifikasi:** `-fsyntax-only` (`g++ 4.9.2`, `-std=c++1y -Wall -Wextra -Wpedantic -Iinclude -Itests`) pada kedua file exit 0; ini hanya bukti kompilasi sintaks, **bukan** bukti test runtime berhasil. **Runtime aplikasi dan test binary tetap BELUM DIUJI** karena WDAC; test baru belum dieksekusi. **Schema SQLite tidak diubah** dan tetap tidak memvalidasi kalender — validasi kalender kini berada di lapisan aplikasi (`InputValidator::date()`), sehingga input SQL langsung di luar aplikasi masih bisa menyimpan tanggal mustahil.

**W5 — SELESAI (DIPERBAIKI 2026-12-09).** `src/service/AcademicService.cpp` (dulu `:47`, kini `validateGrade` di `:47-62`) sebelumnya memvalidasi `nilaiAngka` lewat `InputValidator::real(std::to_string(nilaiAngka), …)`: `100.0000001` dibulatkan menjadi `"100.000000"` sehingga lolos validasi aplikasi lalu ditolak CHECK database sebagai `DbError`, bukan `ValidationError`; CLI tidak terkena karena memvalidasi string asli di `src/main.cpp:210-211`. **Status:** `validateGrade()` kini memeriksa `double` langsung — `if (!std::isfinite(nilaiAngka) || nilaiAngka < 0.0 || nilaiAngka > 100.0)` melempar `ValidationError("Nilai harus antara 0 dan 100")` (`:52-54`); tidak ada lagi `std::to_string(nilaiAngka)`; batas 0.0 dan 100.0 inklusif; NaN dan infinity ditolak. `addGrade()` (`:148`) dan `updateGrade()` (`:165`) memakai fungsi yang sama, dan pengecekan nilai berjalan sebelum penulisan repository (`grades_.insert`/`grades_.update`). `#include <cmath>` ditambahkan; signature/API publik, `InputValidator::real()`, dan schema tidak berubah. **Test:** `tests/test_db.cpp` menambah helper `addGradeThrowsValidation` yang membedakan `ValidationError` dari `DbError`, plus test service-level: `0.0`, `100.0`, dan `87.5` diterima dengan ID valid (tahun akademik berbeda agar tidak melanggar `UNIQUE(mahasiswa_id, mata_kuliah_id, tahun_akademik)`); `100.0000001`, `-0.0000001`, `101.0`, `-1.0`, NaN, `+infinity`, dan `-infinity` ditolak sebagai `ValidationError`. **Verifikasi:** `-fsyntax-only` dengan GCC 4.9.2 mode C++14 (`-std=c++1y -Wall -Wextra -Wpedantic -Iinclude -Ithird_party/sqlite/sqlite-amalgamation-3550000 -Itests`) pada `src/service/AcademicService.cpp` dan `tests/test_db.cpp` exit 0 tanpa warning; ini hanya bukti kompilasi sintaks, **bukan** bukti test runtime berhasil. **Runtime aplikasi dan test binary tetap BELUM DIUJI** karena keterbatasan Windows Code Integrity (WDAC); test baru belum dieksekusi. **Catatan non-blocking:** `updateGrade()` belum memiliki test langsung — logika validasinya tercakup lewat `addGrade()` karena memakai `validateGrade()` yang sama, tetapi jalur update belum diuji end-to-end.

**W6 — Ranking tie pecahan tidak stabil.** `src/analytics/Analytics.cpp:94-107`: `[0.1,0.2]` → `0.15000000000000002`, `[0.15]` → `0.15`; comparator `!=`/`<` menganggap berbeda sehingga tie tidak terdeteksi. Tidak muncul pada nilai 0.5-granularity, tetapi `nilai_angka` bertipe `REAL`.

**W7 — Cakupan tes belum menguji jalur berisiko.** `tests/test_algorithms.cpp:29-88`, `tests/test_analytics.cpp:39-75`, `tests/test_db.cpp:25-121`: tidak ada test stabilitas (nilai int duplikat tidak membedakan order), tie-order NIM, boundary 70/55, `bobotFromPredikat`, `Transaction`, backup/restore gagal, `update()/remove()` false. `tests/test_analytics.cpp:58-71` juga mengindeks vector setelah hanya mengecek `size()`.

**W8 — `build.ps1` bisa salah memilih compiler/make.** `build.ps1:16-18,26-31`: tidak meneruskan `CXX` ke make, fallback hanya cocok untuk versi `4.9.`, dan hanya mencari `mingw32-make`. Dengan `CXX=clang++` di environment, versi g++ dipakai untuk memutuskan `-std` sementara make memakai compiler lain.

**W9 — Rollback gagal ditelan; transaksi tidak punya nesting guard.** `src/db/Transaction.cpp:11-19`: `catch (...)` membuang kegagalan `ROLLBACK`, `active_` tetap true, transaksi berikutnya gagal "cannot start a transaction within a transaction". `Transaction` juga belum dipakai CLI sama sekali.

**W10 — Indeks searching bertipe `int`.** `include/algorithms/Search.hpp:15,25` dan `src/analytics/Analytics.cpp:103`: `static_cast<int>(size)` meluap untuk > `INT_MAX` elemen. Tidak relevan pada skala SIA, tapi merusak sifat library generik.

**W11 — Sentinel grouping rapuh.** `src/analytics/Analytics.cpp:63,70,116,123`: memakai `details.size()` sebagai penanda "tidak ketemu". Saat ini aman (grup selalu lebih kecil), tapi refactor kecil bisa menyebabkan indeks di luar batas.

**W12 — Kode mati/redundan.** `src/models/Grade.cpp:22-36` (`bobotFromPredikat` tidak dipanggil); `src/analytics/Analytics.cpp:88-90,140-142` ternary `count>0` yang tidak mungkin false; `src/service/AcademicService.cpp:201-207` mengurutkan ulang hasil yang sudah `ORDER BY nim`.

**W13 — Portabilitas dan kebersihan minor.** `Makefile:48,63` bergantung PowerShell sehingga `make` gagal di POSIX; `src/main.cpp:259` menerima `argc>2`; error CLI ke `stdout` (`src/main.cpp:316-321`); `sql/schema.sql:36` CHECK tahun hanya panjang (`"abcdefghi"` lolos); sisa folder `build/audit_probe/` sudah dibersihkan pada sesi sebelumnya.

---

## 4. NOT TESTED

**N1 — `build/test_algorithms.exe` belum dijalankan.** Diblokir WDAC. Kompilasi dan link berhasil; hasil assert tidak diketahui. Ref: `docs/05_testing.md:45`.

**N2 — `build/test_analytics.exe` belum dijalankan.** Sama; termasuk kasus ranking tie dan distribusi. Ref: `docs/05_testing.md:46`.

**N3 — `build/test_db.exe` belum dijalankan.** Sama; CRUD, FK, cascade, backup/restore belum terbukti runtime. Ref: `docs/05_testing.md:47`.

**N4 — `build/sia.exe` (CLI end-to-end) belum dijalankan.** Alur `schema → seed → CRUD → search/sort → analitik → backup/restore` belum diverifikasi. Ref: `docs/09_status.md:20-33`.

**N5 — Perilaku runtime backup/restore di bawah konkurensi dan file rusak belum diuji.** Termasuk kasus F3, W1–W3, dan `SQLITE_BUSY` retry. Tidak ada eksekusi yang bisa dilakukan di mesin ini.

**Status runtime tidak diubah:** semua item di atas tetap **belum diuji**. Verifikasi Python SQLite (`docs/05_testing.md:42`) hanya membuktikan DDL/constraint SQL, bukan aplikasi C++.

---

## 5. Kesimpulan

- **PASS:** 12 temuan positif; fondasi kode (schema, prepared statement, RAII, algoritma manual) sehat secara statis.
- **FAIL:** 10 defek terkonfirmasi. Prioritas perbaikan: **F1** (header rebuild) → **F2** (argumen CLI) → **F3** (guard backup/restore) → **F4/F5** (dokumen yang bertentangan dengan kode).
- **Catatan status:** **F8** sudah diperbarui menjadi selesai (§0.2) dan **F9** menjadi selesai sebagai perbaikan dokumentasi (§0.3). Angka dan prioritas di atas adalah hasil audit awal; status temuan lain tidak diubah.
- **WARNING:** 13 risiko/cakupan tes yang belum ditutup; tidak mengubah perilaku normal saat ini.
- **NOT TESTED:** 5 item runtime; WDAC tetap menjadi penghalang.

**Verdict:** Belum layak dinyatakan final. Perbaiki F1–F5, sinkronkan F9, lalu jalankan `make run-tests` dan CLI di mesin yang mengizinkan eksekusi. Baru ubah status runtime di `docs/09_status.md` setelah tes benar-benar dijalankan dan lolos.

**Tidak diubah oleh audit ini:** seluruh source code, `Makefile`, `build.ps1`, dan status runtime. Hanya file laporan ini yang ditulis ulang.

