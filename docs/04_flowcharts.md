# Flowchart — SIA

Diagram dalam format Mermaid (render otomatis di GitHub / VS Code).

## 1. Alur utama aplikasi

```mermaid
flowchart TD
    A[Mulai] --> B[Buka sia.db + PRAGMA]
    B --> C{Parser perintah CLI}
    C -->|mahasiswa| D[CRUD Mahasiswa]
    C -->|matakuliah| E[CRUD Mata Kuliah]
    C -->|nilai| F[CRUD Nilai]
    C -->|mahasiswa cari| G[Search: linear / binary]
    C -->|mahasiswa lihat| H[Sort: bubble / selection / merge]
    C -->|analitik| I[Rata-rata / distribusi / ranking]
    C -->|backup / restore| J[SQLite Backup API]
    C -->|keluar| Z[Selesai]
    D --> K[Validasi input]
    E --> K
    F --> K
    K -->|gagal| L[Tampilkan ValidationError]
    K -->|valid| M[Prepared statement → SQLite]
    M -->|error| N[Tampilkan DbError]
    M -->|sukses| O[Tampilkan hasil]
    L --> C
    N --> C
    O --> C
    G --> C
    H --> C
    I --> C
    J --> C
```

## 2. Alur validasi + eksekusi query

```mermaid
flowchart TD
    A[Input user] --> B{Validator}
    B -->|invalid| C[ValidationError → pesan ke user]
    B -->|valid| D[Bind parameter ke prepared statement]
    D --> E[sqlite3_step]
    E --> F{Kode hasil}
    F -->|ROW / DONE| G[Ambil data / konfirmasi]
    F -->|CONSTRAINT| H[Error: duplikat / FK / CHECK]
    F -->|error lain| I[DbError dari sqlite3_errmsg]
    G --> J[Selesai]
    C --> J
    H --> J
    I --> J
```

## 3. Alur Binary Search

```mermaid
flowchart TD
    A[kiri=0, kanan=n-1] --> B{kiri <= kanan?}
    B -->|tidak| C[Kembalikan -1]
    B -->|ya| D[tengah = kiri + (kanan-kiri)/2]
    D --> E{A[tengah] == target?}
    E -->|ya| F[Kembalikan tengah]
    E -->|A[tengah] < target| G[kiri = tengah+1]
    E -->|A[tengah] > target| H[kanan = tengah-1]
    G --> B
    H --> B
```

## 4. Alur Merge Sort

```mermaid
flowchart TD
    A[mergeSort A] --> B{panjang <= 1?}
    B -->|ya| C[Kembalikan A]
    B -->|tidak| D[bagi dua: kiri, kanan]
    D --> E[mergeSort kiri]
    D --> F[mergeSort kanan]
    E --> G[merge kiri + kanan]
    F --> G
    G --> H[bandingkan kunci, ambil lebih kecil]
    H --> I[sisa elemen ditambahkan]
    I --> C
```

## 5. Alur restore aman

```mermaid
flowchart TD
    A[restore file] --> B{identitas source valid dan berbeda dari DB aktif?}
    B -->|tidak| C[Error: identitas tidak dapat diverifikasi / sama dengan DB aktif]
    B -->|ya| D{file ada?}
    D -->|tidak| E[Error: file tidak ditemukan]
    D -->|ya| F[buka source readonly sebagai check]
    F --> G{integrity_check == ok?}
    G -->|tidak| H[tutup check, LEMPAR error, DB aktif utuh]
    G -->|ya| I{tabel mahasiswa/mata_kuliah/nilai ada?}
    I -->|tidak| H
    I -->|ya| J[tutup check]
    J --> K[buka source readonly sebagai src]
    K --> L[backup API: source → db_aktif, step -1]
    L --> M{step == DONE dan finish == OK?}
    M -->|tidak| N[Error: restore gagal, LEMPAR error]
    M -->|ya| O[Selesai: DB aktif berisi data source]
    C --> P[Selesai]
    E --> P
    H --> P
    N --> P
    O --> P
```

Catatan: tidak ada file `sia.restore.tmp`, penukaran file database, atau pembukaan ulang koneksi. Validasi sumber done sebelum koneksi `src` dibuka; backup API menyalin langsung ke koneksi database aktif. Sesuai implementasi `Database::restoreFrom()` di `src/db/Database.cpp`.
