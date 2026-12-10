-- Data contoh untuk pengujian. Jalankan setelah schema.sql.
-- Aman dijalankan ulang: baris mahasiswa, mata kuliah, dan nilai yang sudah
-- ada dilewati (tidak diduplikasi, tidak ditimpa).
PRAGMA foreign_keys = ON;

BEGIN TRANSACTION;

INSERT OR IGNORE INTO mahasiswa (nim, nama, jenis_kelamin, tanggal_lahir, program_studi) VALUES
    ('20230001', 'Andi Pratama',      'L', '2005-03-12', 'Informatika'),
    ('20230002', 'Budi Santoso',      'L', '2005-07-23', 'Informatika'),
    ('20230003', 'Citra Dewi',        'P', '2005-01-05', 'Sistem Informasi'),
    ('20230004', 'Diana Putri',       'P', '2005-11-30', 'Informatika'),
    ('20230005', 'Eko Wibowo',        'L', '2004-09-14', 'Sistem Informasi'),
    ('20230006', 'Fajar Ramadhan',    'L', '2005-05-18', 'Informatika'),
    ('20230007', 'Gita Anindya',      'P', '2005-02-27', 'Sistem Informasi'),
    ('20230008', 'Hanif Maulana',     'L', '2004-12-01', 'Informatika');

INSERT OR IGNORE INTO mata_kuliah (kode, nama, sks, semester) VALUES
    ('IF101', 'Algoritma dan Struktur Data', 4, 1),
    ('IF102', 'Dasar Pemrograman',           3, 1),
    ('IF201', 'Basis Data',                  4, 3),
    ('SI201', 'Sistem Informasi',            3, 3),
    ('IF301', 'Rekayasa Perangkat Lunak',    4, 5);

-- 20 nilai: dua nilai per mahasiswa pada IF101/IF102, ditambah IF201 untuk
-- empat mahasiswa pertama.
--
-- Referensi memakai NIM mahasiswa dan kode mata kuliah, bukan ID autoincrement,
-- agar tetap menunjuk baris yang benar pada database yang sudah berisi data.
-- Bila NIM atau kode tidak ditemukan, subquery menghasilkan NULL sehingga kolom
-- NOT NULL gagal diisi: seluruh transaksi dibatalkan dan tidak ada nilai yang
-- tersimpan setengah jadi.
DROP TABLE IF EXISTS seed_nilai;

CREATE TEMP TABLE seed_nilai (
    nim            TEXT NOT NULL,
    kode           TEXT NOT NULL,
    nilai_angka    REAL NOT NULL,
    tahun_akademik TEXT NOT NULL
);

INSERT INTO seed_nilai (nim, kode, nilai_angka, tahun_akademik) VALUES
    ('20230001', 'IF101', 88.5, '2025/2026'), ('20230001', 'IF102', 92.0, '2025/2026'),
    ('20230002', 'IF101', 73.0, '2025/2026'), ('20230002', 'IF102', 68.5, '2025/2026'),
    ('20230003', 'IF101', 95.0, '2025/2026'), ('20230003', 'IF102', 89.0, '2025/2026'),
    ('20230004', 'IF101', 56.0, '2025/2026'), ('20230004', 'IF102', 61.0, '2025/2026'),
    ('20230005', 'IF101', 79.5, '2025/2026'), ('20230005', 'IF102', 84.0, '2025/2026'),
    ('20230006', 'IF101', 42.0, '2025/2026'), ('20230006', 'IF102', 55.5, '2025/2026'),
    ('20230007', 'IF101', 90.0, '2025/2026'), ('20230007', 'IF102', 87.5, '2025/2026'),
    ('20230008', 'IF101', 35.0, '2025/2026'), ('20230008', 'IF102', 49.0, '2025/2026'),
    ('20230001', 'IF201', 91.0, '2025/2026'), ('20230002', 'IF201', 77.0, '2025/2026'),
    ('20230003', 'IF201', 93.5, '2025/2026'), ('20230004', 'IF201', 64.0, '2025/2026');

INSERT INTO nilai (mahasiswa_id, mata_kuliah_id, nilai_angka, tahun_akademik)
SELECT (SELECT id FROM mahasiswa   WHERE nim  = s.nim),
       (SELECT id FROM mata_kuliah WHERE kode = s.kode),
       s.nilai_angka,
       s.tahun_akademik
FROM seed_nilai AS s
WHERE NOT EXISTS (
    SELECT 1
    FROM nilai AS n
    WHERE n.mahasiswa_id   = (SELECT id FROM mahasiswa   WHERE nim  = s.nim)
      AND n.mata_kuliah_id = (SELECT id FROM mata_kuliah WHERE kode = s.kode)
      AND n.tahun_akademik = s.tahun_akademik
);

DROP TABLE seed_nilai;

COMMIT;
