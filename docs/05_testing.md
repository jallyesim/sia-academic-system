# Rencana dan Hasil Testing — SIA

## 1. Level pengujian

| Level | File | Cara |
|---|---|---|
| Unit algoritma | `tests/test_algorithms.cpp` | Assert hasil linear/binary search dan ketiga sorting |
| Unit analytics | `tests/test_analytics.cpp` | Assert rata-rata, distribusi, ranking tie, predikat |
| Integrasi DB | `tests/test_db.cpp` | CRUD, prepared statement, constraint, FK, backup/restore |
| Unit parsing argumen CLI | `tests/test_cli_args.cpp` | ID posisional dan mode pencarian: valid diterima, salah format ditolak |
| Dependency header build | `tests/test_build_deps.ps1` | Ubah header → objek harus rebuild dan file `.d` terbentuk |
| Verifikasi schema | Python SQLite (audit) | DDL + constraint dijalankan langsung via `python` |
| End-to-end CLI | manual | `build/sia.exe sia.db` + perintah di README |

## 2. Kasus uji algoritma

- Sorting: array kosong, satu elemen, acak, duplikat, sudah terurut — ketiga algoritma harus menghasilkan urutan yang sama dengan reference.
- Linear search: ketemu di tengah, tidak ketemu.
- Binary search: ketemu di awal/akhir/tengah, tidak ketemu (data terurut).
- Search pada `vector<Student>` memakai NIM sebagai kunci.

## 3. Kasus uji analytics

- `averageOf` untuk empty dan `[60, 80, 100]` → `0` dan `80`.
- Distribusi 6 nilai → A:2, B:1, C:1, D:1, E:1.
- Ranking tie: dua mahasiswa rata-rata 85 berperingkat 1, mahasiswa 60 berperingkat 3.
- Rata-rata per MK: IF101 = 75, IF102 = 87.5.
- Mapping predikat: 85→A, 84.9→B, 39.9→E.

## 4. Kasus uji database

- `schema.sql` menghasilkan 3 tabel wajib; `integrity_check` = `ok`.
- Insert mahasiswa + `findByNim` cocok.
- Duplicate NIM ditolak (`UNIQUE`).
- Insert nilai dengan FK tidak ada ditolak (`FOREIGN KEY`).
- Update nilai tersimpan; `findById` mengembalikan nilai baru.
- Backup → hapus mahasiswa (cascade menghapus nilai) → restore → data kembali.
- Hapus data uji di akhir.

## 5. Status eksekusi

| Pengujian | Status | Bukti |
|---|---|---|
| Schema + constraint via Python SQLite | ✅ **DIJALANKAN & LOLOS** | 8 mahasiswa, 5 MK, 20 nilai; duplicate NIM, SKS>6, gender invalid, nilai>100, FK orphan, duplikat nilai ditolak; cascade hapus berhasil; `integrity_check = ok` |
| Compile + link `sia.exe` | ✅ **BERHASIL** | `build.ps1 -Target all` exit 0, tanpa error/warning |
| Compile + link 4 test binary | ✅ **BERHASIL** | `build.ps1 -Target tests` exit 0 |
| Dependency header (`-MMD -MP`) | ✅ **DIJALANKAN & LOLOS** | `tests/test_build_deps.ps1` → PASS; `build/InputValidator.d` mencantumkan `include/util/InputValidator.hpp` |
| Jalankan `test_algorithms.exe` | ❌ **BELUM DIJALANKAN** | WDAC memblokir eksekusi `.exe` baru |
| Jalankan `test_analytics.exe` | ❌ **BELUM DIJALANKAN** | WDAC memblokir eksekusi `.exe` baru |
| Jalankan `test_db.exe` | ❌ **BELUM DIJALANKAN** | WDAC memblokir eksekusi `.exe` baru |
| Jalankan `test_cli_args.exe` | ❌ **BELUM DIJALANKAN** | WDAC memblokir eksekusi `.exe` baru |
| End-to-end CLI | ❌ **BELUM DIJALANKAN** | WDAC memblokir eksekusi `.exe` baru |

> Kompilasi berhasil **bukan** bukti perilaku runtime. Jangan mengklaim kasus uji di atas lulus sampai dijalankan pada mesin yang mengizinkan eksekusi.

## 6. Cara menyelesaikan pengujian di mesin normal

```powershell
cd <folder project>
make clean
make run-tests
```

Harapan: `test_algorithms: N lulus, 0 gagal`, `test_analytics: N lulus, 0 gagal`, `test_db: N lulus, 0 gagal`, `test_cli_args: N lulus, 0 gagal`.
Jika ada yang gagal, perbaiki kode lalu ulangi; jangan mengubah assert agar tes lolos.
