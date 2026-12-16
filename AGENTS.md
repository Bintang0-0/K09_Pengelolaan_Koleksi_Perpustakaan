# AGENTS.md — Aturan Kerja OpenCode (K09)

## Identitas Proyek
- Kelompok: K09 — Pengelolaan Koleksi Perpustakaan
- Modul: M1-Koleksi, M2-Peminjaman
- Formula akhir: `S = 0.50*M1 + 0.50*M2`
- Implementasi utama: C++17 (g++), console/menu teks, standard library saja

## Aturan Wajib (Tidak Boleh Dilanggar)
- Satu-satunya AI: Big Pickle via OpenCode. Jangan pakai/beralih ke provider/model lain (termasuk fallback).
- FULL STOP jika Big Pickle limit/rate-limit/tidak tersedia/minta upgrade/pembayaran/API key berbayar/akses gratis tidak pasti. Saat FULL STOP: jangan retry berulang, jangan auto-switch, jangan buat akun/layanan baru, jangan aktifkan billing/kartu, jangan tindakan berbiaya. Simpan progres, catat di `PROGRESS.md`, laporkan.
- Full online & full gratis: GitHub repo + Codespaces + OpenCode. Jangan minta kartu kredit/API key berbayar/cloud/db/hosting/domain berbayar.
- Codespaces hanya kuota gratis. Jika habis/indikasi biaya: FULL STOP.
- Jangan taruh token/password/API key/secret/kredensial di source, config, README, commit, atau repo.
- Jangan commit/push/publish tanpa persetujuan eksplisit pengguna bahwa repo boleh public & Pages boleh dipublikasi, dan sudah dicek bebas data pribadi/secret.
- Jika autentikasi GitHub gagal: catat `AUTH_BLOCKED` di `PROGRESS.md`, jangan minta/menampilkan token.
- Jika publikasi diblokir izin/kebijakan: catat `PUBLISH_BLOCKED`/`DEPLOY_BLOCKED`, jangan cari jalan pintas berbayar.

## Standar Teknis
- Data sintetis tepat 30 record, fiktif, bukan data nyata. Default seed `42`; seed sama + algoritma sama = reproducible.
- 6 materi wajib terintegrasi bermakna: Sorting manual (Selection Sort), Searching manual (Linear Search), Pointer, Linked List manual, Stack LIFO manual, Call Stack (fungsi bertingkat).
- Dilarang: `std::sort` sebagai pengganti sorting manual, `std::find` sebagai pengganti searching manual, `std::list` pengganti linked list, `std::stack` pengganti stack.
- Simpan presisi internal; tampilkan skor 2 desimal. Jangan bulatkan indikator sebelum agregasi.
- Status data: `VALID`, `DATA_INCOMPLETE`, `INVALID`. Kosong/tidak diketahui = `DATA_INCOMPLETE` (bukan 0). Di luar rentang = `INVALID`. Record non-VALID tidak masuk ranking.
- Formula/bobot/rubrik = rancangan simulasi UAS dari data dictionary; bukan kebijakan resmi/standar keselamatan/diagnosis/rekomendasi klinis/agronomi/bukti empiris.
- Normalisasi min-max antar 30 record dalam dataset/skenario yang sama. Jika `max==min` skor = 50 (jelaskan).
- Jangan klaim build/test berhasil jika belum dijalankan. Status: `PASS`/`FAIL`/`NOT RUN` berdasarkan bukti.

## Cara Kerja Per Tahap
- Kerjakan 1 prompt per tahap sesuai urutan 01-12. Jangan lompat/lakukan semua sekaligus.
- Baca file proyek sebelum mengubah. Jangan timpa tanpa memeriksa.
- Ubah hanya file yang diperlukan tahap ini. Jangan cetak seluruh dataset/source di chat.
- Setelah tahap selesai: perbarui `PROGRESS.md` dengan bukti aktual (file, perintah, hasil).
- Jangan mulai coding fitur sebelum tahap yang mengharuskannya.

## Struktur Target
- `src/` C++17 (modular), `data/` dataset CSV/teks, `docs/` laporan & metodologi, `web/` demo statis, `docs/` (pages copy jika perlu), `tests/` bukti uji, `logs/` log ringkas.
- File kunci: `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md`, `README.md`, `TEST_PARITY.md`, `WEB_DEMO_URL.txt`.
