# Metode M2 — Peminjaman (K09)

## Tujuan
M2 mengukur prioritas pengelolaan koleksi dari sisi peminjaman. Ini adalah simulasi UAS, bukan kebijakan resmi perpustakaan atau bukti empiris.

## Indikator, Bobot, Arah

| Indikator | Bobot | Satuan | Arah | Sumber field |
|---|---:|---|---|---|
| Frekuensi peminjaman | 50% | kali/periode | BENEFIT | `frekuensi_pinjam` |
| Tren permintaan | 30% | % perubahan | BENEFIT | `tren_permintaan` |
| Tingkat kebutuhan | 20% | level 0–4 | URGENCY (ordinal) | `tingkat_kebutuhan` |

Total bobot M2 = 50 + 30 + 20 = **100%**.

## Rumus Konversi per Indikator

Semua skor indikator berada pada skala 0–100. Presisi internal `double` tidak dibulatkan sebelum agregasi; pembulatan 2 desimal hanya saat tampil.

### 1) Frekuensi peminjaman (BENEFIT, bobot 50%)
`skor = 100 * (x - min) / (max - min)`

`x` = `frekuensi_pinjam` dalam periode seragam. `min/max` dihitung dari record **VALID** saja dalam dataset/skenario yang sama.

### 2) Tren permintaan (BENEFIT, bobot 30%)
`skor = 100 * (x - min) / (max - min)`

`x` = `tren_permintaan` dalam persen. Nilai negatif **valid** dan ikut dinormalisasi (bukan dibuang atau diubah ke 0).

### 3) Tingkat kebutuhan (URGENCY ordinal 0–4, bobot 20%)
`skor = 25 * level`

| Level | Makna simulasi | Skor |
|---:|---|---:|
| 0 | sangat rendah | 0 |
| 1 | rendah | 25 |
| 2 | sedang | 50 |
| 3 | tinggi | 75 |
| 4 | sangat tinggi | 100 |

Nilai di luar rentang 0–4 → `INVALID`.

## Aturan Khusus
- **max == min** pada indikator BENEFIT/URGENCY numerik: skor = 50 untuk seluruh record pada indikator itu (pembagian nol dihindari; asumsi netral dicatat).
- **DATA_INCOMPLETE**: field wajib kosong/tidak diketahui/"N/A"/hilang → tidak diberi skor 0 palsu; M2/S tidak dihitung, tidak masuk ranking.
- **INVALID**: nilai di luar rentang (mis. `frekuensi_pinjam < 0`, `tingkat_kebutuhan` di luar 0–4) → tidak dihitung, tidak masuk ranking.
- Normalisasi min–maks hanya antar 30 record dalam dataset/skenario yang sama; tidak dibandingkan lintas kelompok.

## Agregasi M2

```
M2 = 0.50*skorFrekuensi + 0.30*skorTren + 0.20*skorKebutuhan
```

(Bentuk ekuivalen `Σ((bobot/100) * skor_indikator)`, total bobot 100%.)

## Contoh Perhitungan Manual

Konteks dataset (contoh 4 record VALID):
- `minFrekuensi=0`, `maxFrekuensi=20`
- `minTren=-10.0`, `maxTren=30.0`

### Record X (terbaik)
- Frekuensi 20 → `100*(20-0)/(20-0)=100`
- Tren +30% → `100*(30-(-10))/(30-(-10))=100`
- Kebutuhan level 4 → `25*4=100`
- **M2 = 0.50*100 + 0.30*100 + 0.20*100 = 100.00**

### Record Y (terburuk)
- Frekuensi 0 → 0
- Tren -10% → 0
- Kebutuhan level 0 → 0
- **M2 = 0.00**

### Record Z (tengah)
- Frekuensi 10 → 50
- Tren +10% → `100*(10-(-10))/(30-(-10))=50`
- Kebutuhan level 2 → 50
- **M2 = 0.50*50 + 0.30*50 + 0.20*50 = 25 + 15 + 10 = 50.00**

### Record N (tren negatif valid)
- Frekuensi 5 → `100*(5-0)/20=25`
- Tren -5% → `100*(-5-(-10))/(30-(-10))=100*5/40=12.5`
- Kebutuhan level 1 → 25
- **M2 = 0.50*25 + 0.30*12.5 + 0.20*25 = 12.5 + 3.75 + 5 = 21.25**

## Implementasi (lokasi kode)
- Konversi indikator: `scoreBenefit()`, `scoreLevel()` — `src/algorithms.cpp`
- Konteks min/max (VALID only, termasuk tren): `buildScoreContext()` — `src/algorithms.cpp`
- Agregasi M2: `hitungM2()` / pengisian dalam `hitungS()` — `src/algorithms.cpp`
- Validasi status/rentang: `validateAndSetStatus()` — `src/main.cpp`; `parseCandidateLine()` — `src/linked_list.cpp`
- Test M2: `tests/test_m2.cpp`

## Keterbatasan
- Bobot/rubrik adalah rancangan simulasi UAS dari data dictionary, bukan standar resmi.
- Tren negatif diperlakukan secara linear; tidak ada model musiman/pertumbuhan majemuk.
- Normalisasi min–maks sensitif terhadap outlier dan hanya berlaku dalam dataset yang sama.
- `max==min` memakai skor netral 50; ini asumsi yang dicatat, bukan fakta domain.
- Data sintetis (30 record, seed 42) tidak mewakili peminjaman perpustakaan nyata.
