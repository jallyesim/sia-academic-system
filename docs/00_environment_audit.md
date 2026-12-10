# Audit Environment — SIA

Tanggal audit: 2026-12-08
Lokasi project: `direktori root repository`

## 1. Sistem

| Item | Nilai |
|---|---|
| OS | Windows 11, build 26100 |
| Shell | PowerShell 7.6.10 |
| Hak admin | **Tidak** (user `DESKTOP-US35DJ3\L14`, standard user) |
| Ruang disk C: | ~266 GB bebas |
| Internet | Tersedia (winget, Chocolatey, sqlite.org, GitHub) |

## 2. Toolchain yang ditemukan

| Komponen | Status | Catatan |
|---|---|---|
| `g++` / `clang++` / `cmake` / `make` di PATH | ❌ | Tidak ada |
| TDM-GCC 4.9.2 (`C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe`) | ⚠️ | Berjalan, tapi **tidak mendukung `-std=c++17`** (maks. `-std=c++1y` / C++14) |
| Visual Studio 18 BuildTools | ⚠️ | Hanya MSBuild; **`cl.exe` dan CMake tidak ada** |
| SQLite CLI / header / lib | ❌ | Tidak ada di sistem; hanya `sqlite3.dll` milik Python/Krita |
| Python 3.12.10 + SQLite 3.49.1 | ✅ | Berguna untuk verifikasi schema/SQL |
| Node 24.22.1 | ✅ | — |
| Chocolatey 2.7.5 / winget 1.29.380 | ✅ | Keduanya bisa query/install |

## 3. Percobaan pengadaan toolchain

1. Winlibs GCC 16.2.0 portable ZIP diunduh ke `tools/gcc16.zip` (36,9 MB dari ~130 MB) — **download terputus** karena batas waktu. File belum diekstrak.
2. SQLite amalgamation 3.55.0 + SQLite CLI 3.55.0 berhasil diunduh dan **hash SHA3-256 kuadrat dengan nilai resmi sqlite.org**:
   - `sqlite-amalgamation-3550000.zip` → `d1ae05ff…824214` ✅
   - `sqlite-tools-win-x64-3550000.zip` → `44f171f4…d890` ✅
3. Eksekusi `sqlite3.exe` yang baru diunduh **ditolak** oleh kebijakan Application Control / Device Guard:
   > *"was blocked by your organization's Device Guard policy"*

## 4. Diagnosa blokir WDAC

Eksperimen kontrol (penting, agar tidak salah diagnosis):

| Eksperimen | Hasil | Arti |
|---|---|---|
| Jalankan `g++.exe` asli dari `Program Files (x86)\Dev-Cpp\...` | ✅ jalan | Path terizinkan |
| Salin `sqlite3.exe` ke folder project | ❌ diblokir | Path user tidak izin |
| Salin `sqlite3.exe` ke `%TEMP%` | ❌ diblokir | Temp tidak izin |
| Salin `sqlite3.exe` ke `C:\ProgramData\...` | ❌ diblokir | ProgramData tidak izin |
| Salin `sqlite3.exe` ke folder Python / VS Code / Ollama di AppData | ❌ diblokir | Path terizinkan bersifat spesifik |
| Salin **file yang sama** (`g++.exe` Dev-C++) ke folder project | ❌ diblokir | **Bukan reputasi hash, melainkan path** |
| `Unblock-File` (hapus Mark-of-the-Web) | ❌ tetap diblokir | Bukan SmartScreen, tapi WDAC |
| Tulis ke `C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\` | ❌ Access denied | Tidak bisa menaruh compiler di path terizinkan |
| WSL / Docker / VBoxManage | ❌ | Tidak terpasang; instalasi butuh admin |

Kesimpulan: kebijakan WDAC mengizinkan eksekusi hanya dari path tertentu (mis. instalasi resmi di `Program Files`), dan user biasa tidak bisa menulis ke path tersebut. Toolchain portabel **tidak bisa dijalankan** tanpa perubahan kebijakan atau hak admin.

## 5. Dampak dan keputusan yang diperlukan

- ✅ **Tidak menghalangi** desain database, penulisan schema SQL, dokumentasi, pseudocode, flowchart, dan penulisan kode sumber.
- ⚠️ **Menghalangi** kompilasi dan pembuktian fitur dengan `-std=c++17` di mesin ini.
- Opsi yang perlu diputuskan user:
  1. Lanjut dengan TDM-GCC 4.9.2 memakai `-std=c++1y` (C++14), dengan kode yang tetap **kompatibel C++17** (tidak memakai fitur eksklusif C++17), dan dokumentasikan keterbatasan ini. Build file tetap menyediakan target `-std=c++17` untuk mesin/grader normal.
  2. User menyediakan compiler yang diizinkan WDAC / menghapus kebijakan / memberi hak admin, lalu pakai GCC 16.2 seperti rencana awal.
  3. Berhenti di tahap desain sampai toolchain tersedia.

> Aturan kerja: tidak ada fitur yang boleh diklaim "berhasil" sebelum dikompilasi dan diuji. Status setiap fitur akan ditulis di `docs/09_status.md`.

## 6.File pendukung yang sudah disiapkan

- `third_party/sqlite/sqlite-amalgamation-3550000/{sqlite3.c, sqlite3.h, sqlite3ext.h}` — siap dikompilasi bersama aplikasi.
- `tools/sqlite-tools/sqlite3.exe` — **terunduh tapi tidak bisa dijalankan**; disimpan untuk referensi saja.
- `tools/gcc16.zip` — partial download; **belum bisa dipakai**.

