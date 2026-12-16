# Laporan Validasi Data, Statistik, dan Sensitivitas — K09

Tanggal eksekusi: 2026-12-16 (UTC). Validator: `tools/validate_data.cpp` + `src/validation.cpp` (C++17). Perintah: `g++ -std=c++17 -Wall -Wextra -pedantic tools/validate_data.cpp src/validation.cpp src/linked_list.cpp src/algorithms.cpp -o tools/validate_data && ./tools/validate_data data/dataset_synthetic.csv`. Bukti mentah: `logs/validate_run.log`, build `logs/build_validate_data.log`, test `logs/test_validation.log`.

## 1. Hasil validasi

| Pemeriksaan | Hasil aktual | Status |
|---|---|---|
| Header CSV sesuai data dictionary | exact match 12 kolom | PASS |
| Jumlah baris data | 30 | PASS |
| ID unik | 30 unik, 0 duplikat | PASS |
| Tipe numerik dan format ID | 0 kesalahan | PASS |
| Rentang nilai dan kesesuaian unit | 0 kesalahan (tahun 1990–2026, eksemplar 1–12, kondisi/kebutuhan 0–4, frekuensi 0–90, tren -35–45%) | PASS |
| Kategori dikenal | 0 kesalahan; 5 kategori hadir | PASS |
| Status data | 30 `VALID`, 0 `DATA_INCOMPLETE`/`INVALID` | PASS |
| Origin dan seed | 30 `SYNTHETIC`, seed 42 | PASS |
| Konsistensi turunan M1/M2/S | 0 ketidaksesuaian | PASS |
| Normalisasi min-max | 0 pasangan `max==min`, 0 endpoint mismatch | PASS |
| Hasil akhir | `VALIDATION=PASS` | PASS |

Catatan: pemeriksaan `max==min` juga diuji terpisah di `tests/test_validation.cpp`: `scoreBenefit(7,7,7)` dan `scoreCost(7,7,7)` menghasilkan 50, sesuai aturan pembagian nol.

## 2. Statistik deskriptif

Ringkasan dihitung dari 30 record yang sama. Kuartil memakai interpolasi linier; outlier memakai aturan IQR (`Q1-1.5*IQR`, `Q3+1.5*IQR`) hanya untuk pelaporan, bukan penghapusan data.

| Indikator | Min | Max | Mean | Median | Q1 | Q3 | Outlier (ID) |
|---|---:|---:|---:|---:|---:|---:|---|
| tahun_terbit | 1990 | 2026 | 2011.43 | 2011.50 | 2004.75 | 2019.00 | 0 |
| eksemplar | 1 | 12 | 4.97 | 5.00 | 4.00 | 5.75 | 3 (K09-001, K09-002, K09-018) |
| kondisi_fisik | 0 | 4 | 2.53 | 2.50 | 2.00 | 3.75 | 0 |
| frekuensi_pinjam | 0 | 90 | 29.93 | 31.50 | 20.75 | 37.75 | 1 (K09-002) |
| tren_permintaan (%) | -20.00 | 40.00 | 2.13 | 2.55 | -2.72 | 6.88 | 3 (K09-001, K09-002, K09-028) |
| tingkat_kebutuhan | 0 | 4 | 1.87 | 2.00 | 1.00 | 2.75 | 0 |
| skor_kategori | 20.00 | 100.00 | 47.33 | 40.00 | 30.00 | 70.00 | 0 |
| skor_kebaruan | 0.00 | 100.00 | 59.54 | 59.72 | 40.97 | 80.56 | 0 |
| skor_kelangkaan | 0.00 | 100.00 | 63.94 | 63.64 | 56.82 | 72.73 | 3 (K09-001, K09-002, K09-018) |
| skor_kondisi | 0.00 | 100.00 | 63.33 | 62.50 | 50.00 | 93.75 | 0 |
| skor_frekuensi | 0.00 | 100.00 | 33.26 | 35.00 | 23.06 | 41.94 | 1 (K09-002) |
| skor_tren | 0.00 | 100.00 | 36.89 | 37.58 | 28.79 | 44.79 | 3 (K09-001, K09-002, K09-028) |
| skor_kebutuhan | 0.00 | 100.00 | 46.67 | 50.00 | 25.00 | 68.75 | 0 |
| M1 | 29.96 | 92.97 | 54.66 | 51.48 | 43.08 | 62.83 | 1 (K09-006) |
| M2 | 0.00 | 100.00 | 37.03 | 36.62 | 25.78 | 45.78 | 1 (K09-002) |
| S | 15.00 | 92.50 | 45.85 | 45.72 | 34.32 | 54.14 | 1 (K09-002) |

Frekuensi kategori: Buku teks 5, Fiksi 10, Lainnya 4, Majalah 8, Referensi 3 (total 30). Status: `VALID` 30.

Interpretasi outlier: K09-001 dan K09-002 memang diset deterministik sebagai boundary bawah/atas oleh generator, sehingga kemunculannya sebagai outlier IQR bersifat diharapkan. Outlier tidak berarti `INVALID` dan tidak dihapus dari ranking.

## 3. Hubungan antarvariabel (karakteristik data sintetis)

| Pengamatan aktual | Catatan |
|---|---|
| `frekuensi>=50` (n=1) rata-rata tren 40.00% vs `frekuensi<=20` (n=8) rata-rata tren -9.54% | Arah sesuai pola generator, tetapi kelompok atas hanya satu record (K09-002). |
| `tahun<=2005` (n=8) rata-rata kondisi 1.12 vs `tahun>=2015` (n=12) rata-rata kondisi 3.42 | Arah sesuai pola "buku lebih baru cenderung lebih baik". |
| `eksemplar<=2` (n=2) rata-rata kebutuhan 1.00 vs `eksemplar>=8` (n=3) rata-rata kebutuhan 3.00 | Arah ini **berlawanan** dengan niat generator ("eksemplar sedikit menaikkan kebutuhan"), terutama karena K09-001 diset `eksemplar=1` tetapi `tingkat_kebutuhan=0` sebagai boundary bawah. Ini adalah artefak simulasi, bukan bukti kausal. |

Seluruh hubungan di atas adalah pola buatan dari generator `tools/generate_data.cpp`, bukan bukti empiris, kausal, diagnostik, atau rekomendasi kebijakan perpustakaan.

## 4. Normalisasi, pembagian nol, dan unit

- Empat dimensi ternormalisasi (tahun, eksemplar, frekuensi, tren) masing-masing memiliki `min < max`; tidak ada pembagian nol pada dataset aktif.
- Endpoint diverifikasi: BENEFIT menghasilkan 0 pada nilai minimum dan 100 pada maksimum; COST menghasilkan 100 pada eksemplar minimum dan 0 pada maksimum. Level ordinal 0–4 dipetakan 0/25/50/75/100.
- Aturan fallback `max==min → 50` tidak terpakai pada dataset ini tetapi diuji di unit test dan tidak mengubah baseline.
- Tidak ditemukan ketidaksesuaian unit: tahun dalam rentang 1990–2026, persentase tren dalam -35–45%, level ordinal 0–4, eksemplar 1–12, frekuensi 0–90 kali/periode, seed 42.
- Normalisasi hanya berlaku di antara 30 record dalam dataset/skenario yang sama; perbandingan antar kelompok tidak dilakukan.

## 5. Analisis sensitivitas WHAT-IF

Bobot baseline tidak diubah: M1 = 50/20/15/15, M2 = 50/30/20, sehingga S = 0.50M1 + 0.50M2. Skenario berikut dihitung terpisah dari skor indikator yang sudah tersimpan.

| Skenario | Bobot | Top-5 | Top-5 berubah | Pergeseran peringkat maks | Mean S |
|---|---|---|---:|---:|---:|
| baseline | M1 50/20/15/15; M2 50/30/20; final 50/50 | K09-002, K09-003, K09-006, K09-013, K09-023 | 0 | 0 | 45.85 |
| final_M1_70 | final 70/30 | K09-002, K09-006, K09-003, K09-023, K09-013 | 4 | 5 | 49.37 |
| final_M2_70 | final 30/70 | K09-002, K09-003, K09-013, K09-006, K09-027 | 3 | 4 | 42.32 |
| M1_kategori_40 | M1 40/30/15/15; final 50/50 | sama dengan baseline | 0 | 3 | 46.46 |
| M2_tren_40 | M2 40/40/20; final 50/50 | sama dengan baseline | 0 | 3 | 46.03 |

Temuan: perubahan bobot agregasi final (M1/M2) lebih sensitif daripada pergeseran bobot internal M1/M2 pada dataset ini. K09-002 tetap peringkat 1 di semua skenario. Rincian ada di `logs/validate_run.log`.

## 6. Keterbatasan dan rekomendasi

- Data sepenuhnya sintetis dan fiktif. Jangan digunakan untuk klaim validitas empiris, fairness, diagnosis, keamanan, standar profesional, atau rekomendasi klinis/agronomi.
- Dua record boundary diset manual untuk cakupan rentang; ini menjelaskan outlier IQR dan arah relasi eksemplar–kebutuhan yang tampak berlawanan.
- Kelompok perbandingan pada pemeriksaan relasi kecil (n=1 sampai n=12); hasilnya hanya deskriptif.
- Outlier IQR tidak dihapus karena seluruh record tetap `VALID`; hapus/ubah hanya jika spesifikasi data dictionary direvisi.
- Pertahankan bobot baseline dari data dictionary; perlakukan tabel sensitivitas sebagai skenario hipotetis, bukan hasil optimalisasi.
- Jika diperlukan generalisasi, perbesar jumlah record dengan seed baru dan ulangi validator; jangan membandingkan skor normalisasi lintas kelompok.

## 7. Bukti eksekusi

- `logs/clean_build.log`: 12 target dibangun ulang dengan `-Wall -Wextra -pedantic`, 12/12 exit 0, `CLEAN_BUILD_RESULT=PASS`.
- `logs/test_summary.log`: 9 test runner, total 399 assertion lulus, 0 gagal, `TEST_RUN_RESULT=PASS` (termasuk `test_validation` 28/0).
- `logs/validate_run.log`: `VALIDATION=PASS`, statistik, frekuensi, relasi, dan sensitivitas seperti ditampilkan di atas.
- `logs/build_validate_data.log`, `logs/build_test_validation.log`: build validator dan test tanpa warning/error.
