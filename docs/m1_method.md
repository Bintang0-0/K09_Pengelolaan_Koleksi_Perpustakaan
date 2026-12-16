# Metode M1 — Koleksi (K09)

## Tujuan
M1 mengukur prioritas pengelolaan koleksi perpustakaan secara simulasi berdasarkan kondisi koleksi. Hasil ini **bukan** kebijakan resmi perpustakaan dan **bukan** penilaian mutu buku.

## Indikator, Bobot, Arah

| Indikator | Bobot | Satuan | Arah | Sumber field |
|---|---:|---|---|---|
| Kategori buku | 50% | kategori | CATEGORY | `kategori` |
| Kebaruan terbit | 20% | tahun | BENEFIT | `tahun_terbit` |
| Kelangkaan koleksi | 15% | eksemplar | COST | `eksemplar` |
| Kondisi fisik | 15% | level 0–4 | BENEFIT (ordinal) | `kondisi_fisik` |

Total bobot M1 = 50 + 20 + 15 + 15 = **100%**.

## Rumus Konversi per Indikator

Semua skor indikator berada pada skala 0–100. Presisi internal `double` tidak dibulatkan sebelum agregasi; pembulatan 2 desimal hanya saat tampil.

### 1) Kategori buku (CATEGORY, bobot 50%)
Mapping eksplisit:
- Buku teks = 80
- Referensi = 100
- Fiksi = 40
- Majalah = 30
- Lainnya = 20

Kategori kosong/tidak diketahui → `DATA_INCOMPLETE`. Kategori di luar daftar (tak dikenal) → `INVALID`. Tidak ada angka default diam-diam.

### 2) Kebaruan terbit (BENEFIT, bobot 20%)
`skor = 100 * (x - min) / (max - min)`

`x` = `tahun_terbit`, `min/max` dihitung dari record **VALID** saja dalam dataset/skenario yang sama.

### 3) Kelangkaan koleksi (COST, bobot 15%)
`skor = 100 * (max - x) / (max - min)`

`x` = `eksemplar`. Eksemplar lebih sedikit → skor lebih tinggi (prioritas pengelolaan lebih tinggi).

### 4) Kondisi fisik (ordinal BENEFIT 0–4, bobot 15%)
`skor = 25 * level`

| Level | Makna simulasi | Skor |
|---:|---|---:|
| 0 | sangat baik | 0 |
| 1 | baik | 25 |
| 2 | cukup | 50 |
| 3 | rusak ringan | 75 |
| 4 | rusak berat | 100 |

Nilai di luar 0–4 → `INVALID`.

## Aturan Khusus
- **max == min** pada indikator numerik BENEFIT/COST: skor = 50 untuk seluruh record pada indikator tersebut (dijelaskan sebagai kasus rentang nol).
- **DATA_INCOMPLETE**: field wajib kosong/tidak diketahui/"N/A"/hilang. Record tidak diberi skor 0 palsu; tidak dihitung M1/S dan tidak masuk ranking.
- **INVALID**: nilai di luar rentang atau kategori tak dikenal. Tidak dihitung M1/S dan tidak masuk ranking.
- Normalisasi min–maks hanya antar 30 record dalam dataset/skenario yang sama. Tidak dibandingkan lintas kelompok.

## Agregasi M1

```
M1 = 0.50*skorKategori + 0.20*skorKebaruan + 0.15*skorKelangkaan + 0.15*skorKondisi
```

(Bentuk ekuivalen `Σ((bobot/100) * skor_indikator)`, total bobot 100%.)

## Contoh Perhitungan Manual

Konteks dataset (contoh 3 record VALID):
- `minTahun=2000`, `maxTahun=2020`
- `minEksemplar=1`, `maxEksemplar=11`

### Record T1 (nilai terbaik)
- Kategori = Referensi → 100
- Tahun = 2020 → `100*(2020-2000)/(2020-2000)=100`
- Eksemplar = 1 → `100*(11-1)/(11-1)=100`
- Kondisi = 4 → `25*4=100`
- **M1 = 0.50*100 + 0.20*100 + 0.15*100 + 0.15*100 = 100.00**

### Record T2 (nilai terburuk)
- Kategori = Majalah → 30
- Tahun = 2000 → 0
- Eksemplar = 11 → 0
- Kondisi = 0 → 0
- **M1 = 0.50*30 + 0.20*0 + 0.15*0 + 0.15*0 = 15.00**

### Record T3 (tengah)
- Kategori = Buku teks → 80
- Tahun = 2010 → 50
- Eksemplar = 6 → 50
- Kondisi = 2 → 50
- **M1 = 0.50*80 + 0.20*50 + 0.15*50 + 0.15*50 = 40 + 10 + 7.5 + 7.5 = 65.00**

## Implementasi (lokasi kode)
- Konversi indikator: `scoreKategori()`, `scoreBenefit()`, `scoreCost()`, `scoreLevel()` — `src/algorithms.cpp`
- Konteks min/max (VALID only): `buildScoreContext()` — `src/algorithms.cpp`
- Agregasi M1: `hitungM1()` / pengisian dalam `hitungS()` — `src/algorithms.cpp`
- Validasi status/kategori/rentang: `validateAndSetStatus()` — `src/main.cpp`; `parseCandidateLine()` — `src/linked_list.cpp`
- Test M1: `tests/test_m1.cpp`

## Keterbatasan
- Bobot/rubrik adalah rancangan simulasi UAS dari data dictionary, bukan standar resmi.
- Mapping kategori bersifat ordinal-simulasi (bukan ukuran mutu isi buku).
- Normalisasi min–maks sensitif terhadap outlier dan hanya berlaku dalam dataset yang sama.
- `max==min` memakai skor netral 50; ini asumsi yang dicatat, bukan fakta domain.
- Data sintetis (30 record, seed 42) tidak mewakili koleksi perpustakaan nyata.
