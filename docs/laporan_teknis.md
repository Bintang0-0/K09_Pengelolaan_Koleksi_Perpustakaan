# Laporan Teknis K09 — Pengelolaan Koleksi Perpustakaan

## 1. Masalah dan tujuan

Perpustakaan memerlukan simulasi akademik untuk mengelola koleksi dan membantu prioritas pengadaan/peninjauan. Proyek ini menyediakan:

1. CRUD koleksi berbasis data sintetis 30 record.
2. Perhitungan M1-Koleksi, M2-Peminjaman, dan skor akhir `S`.
3. Ranking prioritas dan pencarian manual.
4. Validasi data, penanganan status, dan undo transaksi.
5. Demo web statis sebagai cermin logika untuk keperluan presentasi.

Seluruh nilai adalah simulasi UAS dari data dictionary. Bukan kebijakan resmi perpustakaan, standar mutu, diagnosis, rekomendasi klinis/agronomi, atau bukti empiris.

## 2. Kebutuhan

- Fungsional: seed 42 menghasilkan tepat 30 record fiktif; menu teks menampilkan data, ranking, pencarian, validasi, CRUD, undo; M1/M2/S sesuai bobot; status `VALID`/`DATA_INCOMPLETE`/`INVALID`.
- Nonfungsional: C++17 `g++`, standard library saja, manual implementation untuk enam materi RPS, presisi internal disimpan, tampilan 2 desimal, deterministik, bebas data pribadi/secret.
- Demo: HTML/CSS/JS statis, dapat disalin ke `docs/` untuk GitHub Pages, paritas logika dengan C++17.

## 3. Desain IPO dan alur utama

**Input:** argumen CLI untuk generator/validator, file `data/dataset_synthetic.csv`, atau input menu konsol.

**Process:** `loadCsv` → linked list → validasi → `buildContext` → normalisasi min-max → `hitungM1`/`hitungM2` → `hitungS` → `selectionSortRanking` → tampil/cari/undo.

**Output:** tabel console, file CSV tersimpan atomik, log bukti, laporan validasi, dan demo web statis.

Alur call stack utama:

```
menuHitung()
  -> hitungS(head)
      -> buildContext(head)
      -> hitungM1(head, ctx) -> skorIndikator(...) -> normalisasiBenefit/Cost/skorLevel
      -> hitungM2(head, ctx) -> skorIndikator(...) -> normalisasiBenefit/skorLevel
      -> hitungS(head, ctx)
```

## 4. Struktur data

- `Candidate`: 10 field + status + alasan + provenance (`SYNTHETIC`, seed).
- `Node`: `Candidate data` + `Node* next` → singly linked list manual.
- `Stack`: array manual `Node* data[STACK_CAPACITY]` + `top` untuk LIFO undo.
- `ScoreContext`: min/max per indikator dan jumlah record VALID.
- `LoadReport`: jumlah loaded/failed dan error struktural.

## 5. Formula dan normalisasi

Benefit: `100*(x-min)/(max-min)`. Cost: `100*(max-x)/(max-min)`. Jika `max == min`, skor = `50` dan dicatat sebagai kasus degenerat.

M1 = `0.50*kategori + 0.20*kebaruan + 0.15*kelangkaan + 0.15*kondisi`.
M2 = `0.50*frekuensi + 0.30*tren + 0.20*kebutuhan`.
Final = `S = 0.50*M1 + 0.50*M2`.

Rubrik kategori: Buku teks 80, Referensi 100, Fiksi 40, Majalah 30, Lainnya 20. Level kondisi/kebutuhan = `25*level` (0..4 → 0..100). Agregasi memakai presisi penuh; pembulatan 2 desimal hanya saat tampilan.

Status: kosong/`N/A`/tidak diketahui → `DATA_INCOMPLETE`; di luar rentang/kategori tak dikenal → `INVALID`; hanya `VALID` dihitung dan diranking.

## 6. Enam materi RPS

| Materi | Implementasi |
|---|---|
| Sorting manual | `selectionSortRanking` di `src/algorithms.cpp`; tanpa `std::sort`. |
| Searching manual | `linearSearchById/Kategori/Judul` di `src/algorithms.cpp`; tanpa `std::find`. |
| Pointer | `Node*`, `Node*&`, pointer ke `Stack`, swap/update via pointer. |
| Linked List manual | `src/linked_list.cpp`; tanpa `std::list`. |
| Stack LIFO manual | `src/stack.cpp`; tanpa `std::stack`; dipakai menu UNDO. |
| Call Stack | `menuHitung → hitungS → hitungM1/M2 → skorIndikator → normalisasi`. |

Detail file/fungsi dan bukti ada di `docs/rps_mapping.md`.

## 7. Generator dan dataset

`tools/generate_data.cpp` memakai LCG sederhana dengan seed default 42. Menjalankan ulang generator dengan seed yang sama menghasilkan file yang sama: SHA256 `2a3256b7e633197916bdbbe933ef11addfca63cae4259000fc69538f75a5f4ed` (`logs/generate_recheck.log`). Dataset tidak mengandung data pribadi dan seluruhnya berlabel `SYNTHETIC`.

## 8. Validasi dan sensitivitas

`tools/validate_data.cpp` memeriksa 30 baris, ID unik, tipe numerik, kategori, rentang, turunan statistik, dan normalisasi. Hasil: `VALIDATION=PASS`, 30 record VALID, 30 ID unik, 0 error (`logs/validate_run.log`).

Skenario WHAT-IF tidak mengubah dataset baseline: single outlier, kategori tak dikenal, field kosong, perubahan tren, dan data lengkap. Detail di `docs/validation_report.md`.

## 9. Pengujian

- `logs/clean_build.log`: 14 target C++17 dengan `-Wall -Wextra -pedantic`, `CLEAN_BUILD_RESULT=PASS`.
- `logs/test_summary.log`: 9 runner, 399 assertion lulus, 0 gagal, `TEST_RUN_RESULT=PASS`.
- `logs/test_stack.log` 131/0, `logs/test_filehandling.log` 28/0, `logs/test_validation.log` 28/0.
- `TEST_PARITY.md`: 5 vektor C++ vs web identik; `diff` kosong; `LOGIC_PARITY=PASS`.
- `logs/web_syntax.log`: `node --check web/app.js` dan `web/data.js` exit 0.

## 10. Demo web

`web/index.html`, `web/style.css`, `web/app.js`, dan `web/data.js` disalin ke `docs/` untuk Pages. Demo menampilkan 30 record, M1/M2/S, ranking Selection Sort manual, Linear Search, dan input WHAT-IF lokal dengan status. Demo tidak mengeksekusi binary C++. Render browser sungguhan belum diuji karena tidak tersedia browser/headless browser; status `NOT RUN`. Lihat `docs/demo_guide.md`.

## 11. Keterbatasan dan risiko

- Rubrik dan bobot adalah simulasi, bukan kebijakan resmi atau standar profesional.
- Dataset fiktif dan kecil; generalisasi empiris tidak diklaim.
- Normalisasi sensitif terhadap min/max; aturan `max==min → 50` menjadi mitigasi.
- `dataOrigin` puzzle: seluruh data sintetis; tidak ada klaim provenance nyata.
- Browser UI dan URL Pages belum terverifikasi; tidak boleh diklaim PASS sebelum deploy disetujui dan diuji.
- Commit/push/publish hanya setelah persetujuan eksplisit dan audit secret/data pribadi.

## 12. Status akhir lokal

Build: **PASS**. Test C++: **PASS**. Validasi: **PASS**. Paritas logika: **PASS**. Browser: **NOT RUN**. Publikasi: **BELUM/DITUNDA** menunggu persetujuan.
