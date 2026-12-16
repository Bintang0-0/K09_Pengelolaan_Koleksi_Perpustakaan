# K09 — Pengelolaan Koleksi Perpustakaan

Praktik akademik M1-Koleksi dan M2-Peminjaman. Implementasi utama: **C++17 console/menu teks**, standard library saja, dengan demo web statis sebagai cermin logika. Seluruh data adalah **30 record sintetis fiktif**, seed default `42`, deterministik dan reproducible.

> Formula, bobot, dan rubrik adalah rancangan simulasi UAS dari data dictionary. Bukan kebijakan resmi, standar keselamatan, diagnosis, rekomendasi klinis/agronomi, atau bukti empiris.

## Ringkasan

- M1: kategori 50%, tahun terbit 20%, eksemplar 15%, kondisi fisik 15%.
- M2: frekuensi pinjam 50%, tren permintaan 30%, tingkat kebutuhan 20%.
- Final: `S = 0.50*M1 + 0.50*M2`.
- Normalisasi min-max pada 30 record dalam satu skenario. Jika `max == min`, skor = `50`.
- Status: `VALID`, `DATA_INCOMPLETE`, `INVALID`. Record non-VALID tetap ditampilkan tetapi tidak masuk ranking.
- Enam materi RPS diterapkan nyata: Sorting manual, Searching manual, Pointer, Linked List manual, Stack LIFO manual, dan Call Stack.

## Struktur

```
src/            implementasi C++17 modular (main, linked_list, algorithms, stack, validation)
data/           dataset_synthetic.csv (30 record) + file uji
tools/          generate_data, validate_data, export_web_data, test_vectors
tests/          runner C++17 + web_parity.test.js
docs/           laporan teknis, panduan demo, mapping RPS, salinan demo Pages
web/            demo statis index.html/style.css/app.js/data.js
logs/           bukti build, test, validasi, dan paritas
```

## Build & jalankan

```sh
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp src/linked_list.cpp src/algorithms.cpp src/stack.cpp -o src/k09_app
./src/k09_app
```

Menu utama: tambah/ubah/hapus, lihat data, ranking, cari, hitung skor, validasi, undo LIFO, dan keluar.

Generator dan validator:

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o tools/generate_data
g++ -std=c++17 -Wall -Wextra -pedantic tools/validate_data.cpp src/validation.cpp src/linked_list.cpp src/algorithms.cpp -o tools/validate_data
./tools/validate_data data/dataset_synthetic.csv
```

## Verifikasi

Bukti aktual terbaru di `logs/`:

- `logs/clean_build.log`: 14 target build C++17, `CLEAN_BUILD_RESULT=PASS`.
- `logs/test_summary.log`: 9 runner, total 399 assertion lulus, 0 gagal, `TEST_RUN_RESULT=PASS`.
- `logs/validate_run.log`: `VALIDATION=PASS`, 30 baris, 30 ID unik, 0 error.
- `logs/generate_recheck.log`: hash SHA256 generator seed 42 = `2a3256b7e633197916bdbbe933ef11addfca63cae4259000fc69538f75a5f4ed`.
- `TEST_PARITY.md`: 5 vektor C++ vs web cocok; diff kosong. Render browser sungguhan masih `NOT RUN`.

Menjalankan ulang test inti:

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tests/test_validation.cpp src/validation.cpp src/linked_list.cpp src/algorithms.cpp -o tests/test_validation
./tests/test_validation
node tests/web_parity.test.js
```

## Demo web

Sumber demo ada di `web/` dan disalin ke `docs/` untuk GitHub Pages. Halaman hanya memakai HTML/CSS/JavaScript statis dan tidak mengeksekusi binary C++. Lihat `docs/demo_guide.md` untuk cara menjalankan lokal dan `WEB_DEMO_URL.txt` untuk status URL.

**Status publikasi:** belum di-deploy. Commit, push, dan GitHub Pages hanya dilakukan setelah ada persetujuan eksplisit bahwa repository boleh publik dan Pages boleh dipublikasikan, serta audit secret/data pribadi selesai.

## Dokumentasi lain

- `PROJECT_SPEC.md` — spesifikasi dan acceptance criteria.
- `docs/laporan_teknis.md` — laporan akhir masalah, desain, struktur data, formula, implementasi, uji, validasi, dan batasan.
- `docs/rps_mapping.md` — pemetaan enam materi RPS ke file/fungsi/bukti aktual.
- `docs/validation_report.md` — statistik, konsistensi, dan skenario sensitivitas.
- `docs/test_plan.md` — rencana pengujian TP-01…TP-20.
- `PROGRESS.md` — progres tahap 01–12 dengan bukti aktual.
