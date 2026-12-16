# Data Dictionary — Dataset Sintetis K09

## Metadata
- File: `data/dataset_synthetic.csv`
- Jumlah record: **30** (tepat)
- `data_origin`: `SYNTHETIC` (fiktif, bukan data nyata)
- `seed`: `42` (default; seed sama + algoritma sama = hasil reproducible)
- Generator: `tools/generate_data.cpp` (C++17, `<random>`)
- Perintah: `g++ -std=c++17 -Wall -Wextra -pedantic tools/generate_data.cpp -o tools/generate_data && ./tools/generate_data 42`

## Definisi Kolom
| Kolom | Tipe | Satuan/Rentang | Wajib | Keterangan |
|---|---|---|---|---|
| `id` | string | `K09-001`..`K09-030` | ya | ID unik, tidak duplikat |
| `judul` | string | teks fiktif | ya | Judul buku fiktif (dengan vol/nomor) |
| `kategori` | string (kategori) | {Buku teks, Referensi, Fiksi, Majalah, Lainnya} | ya | Kategori koleksi (rubrik M1) |
| `tahun_terbit` | int | 1990–2026 (tahun) | ya | Tahun terbit; lebih baru cenderung skor kebaruan tinggi (BENEFIT) |
| `eksemplar` | int | 1–12 (eksemplar) | ya | Jumlah eksemplar; lebih sedikit = skor kelangkaan lebih tinggi (COST) |
| `kondisi_fisik` | int (ordinal) | 0–4 (level) | ya | 0=sangat buruk .. 4=sangat baik (BENEFIT) |
| `frekuensi_pinjam` | int | 0–90 (kali/periode) | ya | Frekuensi peminjaman periode seragam (BENEFIT) |
| `tren_permintaan` | double | -35.0 s.d. 45.0 (%) | ya | Persentase perubahan permintaan; negatif valid (BENEFIT, dinormalisasi) |
| `tingkat_kebutuhan` | int (ordinal) | 0–4 (level) | ya | 0=rendah .. 4=sangat tinggi (URGENCY, diperlakukan BENEFIT) |
| `status` | enum string | VALID/DATA_INCOMPLETE/INVALID | ya | Status kualitas record |
| `data_origin` | string | SYNTHETIC | ya | Penanda data sintetis |
| `seed` | int | 42 | ya | Seed generator |

## Distribusi & Hubungan yang Dibangun (simulasi, bukan kausalitas empiris)
- `kategori` dipilih acak berbobot (Buku teks 30%, Referensi 20%, Fiksi 25%, Majalah 15%, Lainnya 10%) agar semua kategori terwakili.
- `tahun_terbit` acak 1995–2025 dengan bias kecil per kategori (Referensi/Buku teks cenderung lebih baru) + noise.
- `eksemplar` bergantung pada kategori (Referensi cenderung sedikit, Fiksi lebih banyak) + noise, di-clamp 1–12.
- `frekuensi_pinjam` dipengaruhi kategori dan kebaruan (`tahun_terbit`) + noise; di-clamp 0–90.
- `tren_permintaan` dipengaruhi `frekuensi_pinjam` dan `tahun_terbit` + noise; boleh negatif; dibulatkan 1 desimal; di-clamp -35..45.
- `kondisi_fisik` dipengaruhi umur (2026 - tahun_terbit) dan pemakaian (`frekuensi_pinjam` tinggi menurunkan kondisi) + noise; di-clamp 0–4.
- `tingkat_kebutuhan` dipengaruhi `frekuensi_pinjam`, kelangkaan (`eksemplar` kecil), `kondisi_fisik` buruk, dan `tren_permintaan` tinggi; di-clamp 0–4.
- Dua record pertama diset deterministik untuk cakupan batas (bawah/atas rentang) agar edge case teruji; tetap VALID & sintetis.

## Status Data
- `VALID`: semua field wajib terisi, dalam rentang, kategori dikenal.
- `DATA_INCOMPLETE`: field wajib kosong/tidak diketahui/"N/A" — bukan skor 0 (akan dipisah sebagai fixture uji jika diperlukan).
- `INVALID`: di luar rentang/kategori tak dikenal.
- Hanya `VALID` yang dihitung M1/M2/S dan masuk ranking.

## Asumsi & Keterbatasan
- Data sepenuhnya fiktif untuk simulasi UAS; tidak merepresentasikan koleksi perpustakaan nyata.
- Bobot/rubrik adalah rancangan simulasi, bukan kebijakan resmi perpustakaan.
- Hubungan antarvariabel bersifat pola probabilistik buatan (plausible) untuk keperluan pengujian, bukan bukti kausalitas/empiris.
- Normalisasi min-max dilakukan antar 30 record dalam dataset/skenario yang sama; skor tidak dibandingkan lintas kelompok.
- `tren_permintaan` negatif adalah valid (penurunan permintaan) dan tetap dinormalisasi BENEFIT.
