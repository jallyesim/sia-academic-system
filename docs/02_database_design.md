# Desain Database SIA

Storage: **SQLite 3.55.0**, file `sia.db`. SQL di `sql/schema.sql` (idempoten) dan `sql/seed.sql`.

## 1. Model entitas

```
  MAHASISWA                      MATA_KULIAH
  ─────────                      ───────────
  id (PK)                        id (PK)
  nim (UNIQUE)                   kode (UNIQUE)
  nama                           nama
  jenis_kelamin                  sks
  tanggal_lahir                  semester
  program_studi                  created_at
  created_at                     updated_at
  updated_at
       │                               │
       │ 1                             │ 1
       │                               │
       └───────────┐       ┌───────────┘
                   │ N   N │
                NILAI
                ─────
                id (PK)
                mahasiswa_id (FK → mahasiswa.id)
                mata_kuliah_id (FK → mata_kuliah.id)
                nilai_angka (0..100)
                tahun_akademik
                created_at, updated_at
                UNIQUE(mahasiswa_id, mata_kuliah_id, tahun_akademik)
```

Kardinalitas:
- Satu mahasiswa memiliki **0..N** nilai.
- Satu mata kuliah memiliki **0..N** nilai.
- Satu nilai dimiliki **tepat satu** mahasiswa dan **tepat satu** mata kuliah.

## 2. Definisi tabel

### `mahasiswa`

| Kolom | Tipe | Constraint | Alasan |
|---|---|---|---|
| `id` | INTEGER | PK, AUTOINCREMENT | ID stabil, tidak dipakai ulang setelah hapus |
| `nim` | TEXT | NOT NULL, UNIQUE, `length(trim(nim)) BETWEEN 3 AND 30` | Identitas unik mahasiswa |
| `nama` | TEXT | NOT NULL, `length(trim(nama)) BETWEEN 2 AND 100` | Validasi dasar |
| `jenis_kelamin` | TEXT | NOT NULL, `IN ('L','P')` | Domain terbatas |
| `tanggal_lahir` | TEXT | NULL, `CHECK (tanggal_lahir IS NULL OR date(tanggal_lahir) IS NOT NULL)` | Format ISO `YYYY-MM-DD`. `date()` menormalkan tanggal kalender yang tidak ada (mis. `2005-02-31` → `2005-03-03`), jadi CHECK ini **tidak** memvalidasi kalender secara penuh |
| `program_studi` | TEXT | NOT NULL, panjang 2..50 | — |
| `created_at` | TEXT | NOT NULL, DEFAULT `datetime('now')` | Audit |
| `updated_at` | TEXT | NOT NULL, DEFAULT `datetime('now')` | Audit, di-update manual |

### `mata_kuliah`

| Kolom | Tipe | Constraint | Alasan |
|---|---|---|---|
| `id` | INTEGER | PK, AUTOINCREMENT | — |
| `kode` | TEXT | NOT NULL, UNIQUE, panjang 3..20 | Kode MK unik |
| `nama` | TEXT | NOT NULL, panjang 2..100 | — |
| `sks` | INTEGER | NOT NULL, `BETWEEN 1 AND 6` | Rentang SKS wajar |
| `semester` | INTEGER | NOT NULL, `BETWEEN 1 AND 8` | — |
| `created_at`, `updated_at` | TEXT | NOT NULL, DEFAULT `datetime('now')` | Audit |

### `nilai`

| Kolom | Tipe | Constraint | Alasan |
|---|---|---|---|
| `id` | INTEGER | PK, AUTOINCREMENT | — |
| `mahasiswa_id` | INTEGER | NOT NULL, FK → `mahasiswa(id)` `ON DELETE CASCADE ON UPDATE CASCADE` | Integritas referensial |
| `mata_kuliah_id` | INTEGER | NOT NULL, FK → `mata_kuliah(id)` `ON DELETE CASCADE ON UPDATE CASCADE` | Integritas referensial |
| `nilai_angka` | REAL | NOT NULL, `BETWEEN 0 AND 100` | Rentang nilai |
| `tahun_akademik` | TEXT | NOT NULL, `length(...) = 9` | Format `YYYY/YYYY` |
| `created_at`, `updated_at` | TEXT | NOT NULL, DEFAULT `datetime('now')` | Audit |
| UNIQUE | | (`mahasiswa_id`, `mata_kuliah_id`, `tahun_akademik`) | Satu nilai per MK per tahun |

> **Predikat tidak disimpan** karena merupakan turunan deterministik dari `nilai_angka`. Dihitung di lapisan `models/Grade.hpp` agar tidak ada duplikasi sumber kebenaran. (SQLite generated columns didukung di 3.55, tetapi dihindari agar schema tetap kompatibel dengan SQLite lama.)

## 3. Index

| Index | Tabel | Kolom | Dipakai untuk |
|---|---|---|---|
| `idx_nilai_mahasiswa` | nilai | `mahasiswa_id` | ambil semua nilai satu mahasiswa |
| `idx_nilai_mk` | nilai | `mata_kuliah_id` | ambil semua nilai satu MK |
| `idx_mahasiswa_nama` | mahasiswa | `nama` | pencarian/urut berdasarkan nama |
| `idx_mata_kuliah_kode` | mata_kuliah | `kode` | lookup kode (UNIQUE sudah mengindeks, index eksplisit tetap dibuat untuk konsistensi pola) |

## 4. PRAGMA

- `PRAGMA foreign_keys = ON;` — wajib per koneksi.
- `PRAGMA journal_mode = WAL;` — konkurensi baca/tulis lebih baik.
- `PRAGMA busy_timeout = 5000;` — toleransi lock singkat.
- `PRAGMA user_version = 1;` — penanda versi schema untuk migrasi.

## 5. Migrasi

Versi 1 = schema awal. File `schema.sql` memakai `CREATE TABLE IF NOT EXISTS`, sehingga aman dijalankan ulang. Perubahan schema berikutnya harus menaikkan `user_version` dan ditulis sebagai `sql/migrations/002_....sql`.

## 6. Predikat (mapping, dipakai analytics)

| Rentang `nilai_angka` | Predikat | Bobot |
|---|---|---|
| 85 – 100 | A | 4,0 |
| 70 – 84,99 | B | 3,0 |
| 55 – 69,99 | C | 2,0 |
| 40 – 54,99 | D | 1,0 |
| 0 – 39,99 | E | 0,0 |

Distribusi nilai memakai bucket ini. Ranking memakai rata-rata `nilai_angka` (bukan IPK bobot SKS) agar sederhana dan dapat diuji; ranking dengan tie memakai *competition ranking* (1, 2, 2, 4).
