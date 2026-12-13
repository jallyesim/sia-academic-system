# Pseudocode — SIA

Notasi: `A[i]` adalah elemen ke-i (indeks 0..n-1). Semua algoritma diimplementasikan **manual**.

---

## 1. Linear Search (cari mahasiswa berdasarkan NIM)

```
FUNGSI linearSearchByNim(A, n, target):
    UNTUK i = 0 .. n-1:
        JIKA A[i].nim == target:
            KEMBALIKAN i
    KEMBALIKAN -1
```
Kompleksitas: O(n) waktu, O(1) ruang. Dipakai pada data tak terurut.

---

## 2. Binary Search (cari mahasiswa berdasarkan NIM, data sudah terurut)

```
FUNGSI binarySearchByNim(A, n, target):
    kiri ← 0; kanan ← n - 1
    SELAMA kiri <= kanan:
        tengah ← kiri + (kanan - kiri) / 2   // hindari overflow
        JIKA A[tengah].nim == target: KEMBALIKAN tengah
        JIKA A[tengah].nim < target: kiri ← tengah + 1
        JIKA tidak: kanan ← tengah - 1
    KEMBALIKAN -1
```
Kompleksitas: O(log n) waktu, O(1) ruang. **Prasyarat**: `A` terurut ascending menurut `nim`.

---

## 3. Bubble Sort

```
FUNGSI bubbleSort(A, n):
    UNTUK i = 0 .. n-2:
        swapped ← false
        UNTUK j = 0 .. n-2-i:
            JIKA kunci(A[j]) > kunci(A[j+1]):
                tukar A[j], A[j+1]
                swapped ← true
        JIKA swapped == false: HENTIKAN        // early exit
```
Kompleksitas: O(n²) terburuk, O(n) terbaik (sudah terurut), O(1) ruang. Stabil.

---

## 4. Selection Sort

```
FUNGSI selectionSort(A, n):
    UNTUK i = 0 .. n-2:
        minIdx ← i
        UNTUK j = i+1 .. n-1:
            JIKA kunci(A[j]) < kunci(A[minIdx]): minIdx ← j
        JIKA minIdx != i: tukar A[i], A[minIdx]
```
Kompleksitas: O(n²) semua kasus, O(1) ruang. Tidak stabil (implementasi ini).

---

## 5. Merge Sort

```
FUNGSI mergeSort(A):
    JIKA panjang(A) <= 1: KEMBALIKAN A
    tengah ← panjang(A) / 2
    kiri  ← mergeSort(A[0 .. tengah-1])
    kanan ← mergeSort(A[tengah .. akhir])
    KEMBALIKAN merge(kiri, kanan)

FUNGSI merge(kiri, kanan):
    hasil ← array kosong; i ← 0; j ← 0
    SELAMA i < panjang(kiri) DAN j < panjang(kanan):
        JIKA kunci(kiri[i]) <= kunci(kanan[j]):
            hasil.tambah(kiri[i]); i ← i+1
        JIKA tidak:
            hasil.tambah(kanan[j]); j ← j+1
    SELAMA i < panjang(kiri): hasil.tambah(kiri[i]); i ← i+1
    SELAMA j < panjang(kanan): hasil.tambah(kanan[j]); j ← j+1
    KEMBALIKAN hasil
```
Kompleksitas: O(n log n) semua kasus, O(n) ruang tambahan. Stabil (`<=` pada merge).

> Fungsi `kunci(x)` dapat berupa `nim`, `kode`, atau `nilai_angka` tergantung pemanggil. Di C++, diimplementasikan sebagai overload dengan fungsi pembanding eksplisit, bukan `std::sort`.

---

## 6. CRUD (contoh: tambah nilai)

Lapisan service memakai identitas stabil (NIM dan kode mata kuliah), lalu me-resolve keduanya menjadi ID sebelum memanggil repository:

```
FUNGSI AcademicService.addGrade(nim, kode, nilaiAngka, tahun):
    InputValidator: nim (3..30), kode (3..20), nilaiAngka 0..100, tahun akademik
    JIKA StudentRepository.findByNim(nim) tidak ketemu:
        LEMPAR ValidationError("Mahasiswa dengan NIM ... tidak ditemukan")
    JIKA CourseRepository.findByKode(kode) tidak ketemu:
        LEMPAR ValidationError("Mata kuliah dengan kode ... tidak ditemukan")
    grade ← Grade{ mahasiswaId = student.id, mataKuliahId = course.id,
                   nilaiAngka = nilaiAngka, tahunAkademik = tahun }
    KEMBALIKAN GradeRepository.insert(grade)
```

Di repository, ID hasil resolusi di atas yang diikat ke prepared statement:

```
FUNGSI GradeRepository.insert(grade):
    stmt ← prepared("INSERT INTO nilai (mahasiswa_id, mata_kuliah_id, nilai_angka, tahun_akademik) VALUES (?, ?, ?, ?)")
    ikat stmt dengan (grade.mahasiswaId, grade.mataKuliahId, grade.nilaiAngka, grade.tahunAkademik)
    stmt.execute()   // Statement::execute melempar DbError berisi pesan sqlite3_errmsg
    KEMBALIKAN sqlite3_last_insert_rowid()
```
Update dan delete memakai pola prepared statement yang sama dengan klausa `WHERE id = ?`.
Read memakai `SELECT ... WHERE` sebagai prepared statement atau `SELECT` tanpa parameter.

---

## 7. Analitik

### Rata-rata
```
FUNGSI averageOf(values):
    JIKA values kosong: KEMBALIKAN 0
    total ← 0
    UNTUK setiap v: total ← total + v
    KEMBALIKAN total / panjang(values)
```

### Distribusi nilai
```
FUNGSI distribute(values):
    bucket ← {A:0, B:0, C:0, D:0, E:0}
    UNTUK setiap v:
        JIKA   v >= 85: bucket.A++
        JELAS JIKA v >= 70: bucket.B++
        JELAS JIKA v >= 55: bucket.C++
        JELAS JIKA v >= 40: bucket.D++
        JIKA tidak: bucket.E++
    KEMBALIKAN bucket
```

### Ranking (competition ranking)
```
FUNGSI rankByAverage(records):
    urutkan records menurut rata-rata DESC (manual: mergeSort + comparator)
    results ← []
    peringkat ← 1
    UNTUK i = 0 .. n-1:
        JIKA i > 0 DAN rata[i] < rata[i-1]: peringkat ← i + 1
        results.tambah(peringkat, records[i])
    KEMBALIKAN results
```
Tie mendapat peringkat sama; peringkat berikutnya melompat (1, 2, 2, 4).

---

## 8. Backup / restore

```
FUNGSI backup(destination):
    src ← buka DB aktif; dst ← buka destination
    bak ← sqlite3_backup_init(dst, "main", src, "main")
    sqlite3_backup_step(bak, -1)   // salin semua halaman sekaligus
    sqlite3_backup_finish(bak); tutup dst

FUNGSI restore(source):
    JIKA identitas source sama dengan DB aktif ATAU tidak dapat diverifikasi: LEMPAR error
    JIKA file source tidak ada: LEMPAR error
    // Validasi sumber dalam scope tertutup sebelum menyentuh DB aktif.
    check ← buka source (readonly)
    JIKA integrity_check(check) != "ok": tutup check; LEMPAR error; DB aktif tidak berubah
    JIKA tabel mahasiswa/mata_kuliah/nilai hilang:
        tutup check; LEMPAR error; DB aktif tidak berubah
    tutup check
    // Salin langsung ke koneksi DB aktif; tanpa file temporary, swap, atau reopen.
    src ← buka source (readonly)
    bak ← sqlite3_backup_init(db_aktif, "main", src, "main")
    sqlite3_backup_step(bak, -1)   // salin semua halaman sekaligus
    sqlite3_backup_finish(bak); tutup src
```

Catatan: `restore` tidak memakai file `sia.restore.tmp`, tidak mengganti file database, dan tidak membuka ulang koneksi. Validasi dilakukan lebih dulu pada koneksi readonly terpisah yang ditutup sebelum koneksi `src` dibuka; setelah itu backup API menimpa database aktif secara langsung. Rincian dan batasan (termasuk fail-closed pada identitas file) ada di `docs/01_architecture.md` §6.
