# PROJECT_SPEC — K09 Pengelolaan Koleksi Perpustakaan

## 1. Identitas
- Kelompok: K09
- Studi kasus: Pengelolaan koleksi perpustakaan
- Modul: M1-Koleksi, M2-Peminjaman
- Formula akhir: `S = 0.50*M1 + 0.50*M2`
- Implementasi utama: C++17 (g++, standard library), console/menu teks
- Demo web statis (HTML/CSS/JS) sebagai pelengkap uji, bukan pengganti C++

## 2. Masalah
Perpustakaan perlu memprioritaskan pengelolaan koleksi (pengadaan ulang, perawatan, penataan) berdasarkan kondisi koleksi dan pola peminjaman. Penilaian manual rawan tidak konsisten; diperlukan aplikasi kecil yang menghitung skor modul dan peringkat prioritas secara transparan dari data sintetis.

## 3. Tujuan
- Menghasilkan ranking prioritas pengelolaan koleksi dari 30 data sintetis.
- Menerapkan 6 materi RPS (sorting, searching, pointer, linked list, stack, call stack) secara nyata.
- Menyediakan bukti perhitungan M1/M2/S yang dapat diaudit.

## 4. Aktor
- Petugas perpustakaan (pengguna console): kelola data, hitung skor, lihat ranking.
- Dosen/penguji: menjalankan build/test, memeriksa source & demo web.

## 5. Ruang Lingkup
**Fitur inti (in-scope):**
- Load/generate 30 record sintetis (seed default 42) dan simpan/muat CSV.
- CRUD record koleksi (via linked list manual).
- Validasi status `VALID`/`DATA_INCOMPLETE`/`INVALID`.
- Hitung skor indikator, M1, M2, S (presisi internal, tampil 2 desimal).
- Ranking berdasarkan S (Selection Sort manual, descending) untuk record VALID.
- Pencarian berdasarkan ID/judul (Linear Search manual).
- Riwayat aksi (undo-like log) dengan Stack LIFO manual.
- Laporan ringkas & ekspor hasil.

**Non-fitur (out-of-scope):**
- Database/server/backend, autentikasi nyata, integrasi API eksternal.
- Data nyata mahasiswa/warga/pasien/pelanggan.
- Rekomendasi kebijakan resmi; hasil hanya simulasi UAS.

## 6. Kebutuhan Fungsional
- FR1: Sistem memuat/generate tepat 30 record fiktif reproducible (seed 42).
- FR2: Sistem menambah, menampilkan, mengubah, menghapus record (CRUD).
- FR3: Sistem memvalidasi field dan menetapkan status record.
- FR4: Sistem menghitung M1, M2, S sesuai bobot/arah/rubrik.
- FR5: Sistem mengurutkan record VALID berdasarkan S secara descending (manual sort).
- FR6: Sistem mencari record berdasarkan ID/judul (manual linear search).
- FR7: Sistem mencatat aksi ke stack dan dapat undo aksi terakhir (LIFO).
- FR8: Sistem menyimpan/memuat data dari file teks/CSV.
- FR9: Sistem menampilkan ringkasan (jumlah valid/incomplete/invalid, top-N).

## 7. Kebutuhan Nonfungsional
- C++17, build dengan `g++`, hanya standard library.
- Berjalan di GitHub Codespaces (Linux) tanpa biaya.
- Deterministik untuk seed sama.
- Kode modular, mudah diuji; tidak ada secret/kredensial.

## 8. Input — Proses — Output
- **Input:** dataset CSV 30 record; input menu/field dari pengguna.
- **Proses:** validasi → konversi skor indikator (BENEFIT/COST/URGENCY/CATEGORY) → agregasi M1/M2 → S → sorting/searching → kelola riwayat stack → simpan file.
- **Output:** tabel data+skor (2 desimal), ranking VALID, hasil pencarian, log status, file CSV hasil.

## 9. Data Dictionary & Indikator (K09)

| Modul | Indikator | Bobot | Satuan | Arah | Rubrik/metode |
|---|---|---:|---|---|---|
| M1 | Kategori buku | 50% | kategori | CATEGORY | Buku teks=80; Referensi=100; Fiksi=40; Majalah=30; Lainnya=20 (relevansi simulasi, bukan mutu) |
| M1 | Kebaruan terbit | 20% | tahun | BENEFIT | Normalisasi BENEFIT tahun terbit dalam dataset |
| M1 | Kelangkaan koleksi | 15% | eksemplar | COST | Eksemplar lebih sedikit → skor kebutuhan pengelolaan lebih tinggi |
| M1 | Kondisi fisik | 15% | level 0–4 | BENEFIT | Level 0–4 = 0,25,50,75,100 |
| M2 | Frekuensi peminjaman | 50% | kali/periode | BENEFIT | Frekuensi lebih tinggi dalam periode seragam |
| M2 | Tren permintaan | 30% | % perubahan | BENEFIT | Pertumbuhan lebih tinggi; nilai negatif valid dan dinormalisasi |
| M2 | Tingkat kebutuhan | 20% | level 0–4 | URGENCY | Level 0–4 = 0,25,50,75,100 |

- Total bobot M1 = 50+20+15+15 = 100%. Total bobot M2 = 50+30+20 = 100%.
- Agregasi modul: `M = Σ((bobot/100) * skor_indikator_0_100)`.
- Skor akhir: `S = 0.50*M1 + 0.50*M2`.

## 10. Aturan Konversi Skor
- BENEFIT: `score = 100 * (x - min) / (max - min)`.
- COST: `score = 100 * (max - x) / (max - min)`.
- URGENCY: diperlakukan seperti BENEFIT (nilai lebih besar = prioritas lebih tinggi).
- Jika `max == min`: skor = 50 untuk seluruh record pada indikator itu (dicatat/dijelaskan).
- Ordinal level 0–4 (BENEFIT/URGENCY): 0,25,50,75,100. (Ordinal COST 0–4: 100,75,50,25,0; tidak dipakai di K09 tapi jadi referensi umum).
- Kategori: mapping eksplisit; kategori tak dikenal/tak terdefinisi → `DATA_INCOMPLETE`/`INVALID` (bukan angka diam-diam).
- Normalisasi min-max dihitung antar 30 record dalam dataset/skenario yang sama. Jangan bandingkan lintas kelompok.
- Simpan presisi internal; tampilkan 2 desimal. Jangan bulatkan indikator sebelum agregasi.

## 11. Status Data
- `VALID`: semua field wajib ada, tipe/rentang valid, kategori dikenal.
- `DATA_INCOMPLETE`: ada field wajib kosong/tidak diketahui/"N/A"/hilang; bukan skor 0.
- `INVALID`: nilai di luar rentang (mis. level <0 atau >4, eksemplar negatif, kategori tak dikenal yang disepakati invalid, tahun tidak masuk akal).
- Hanya record `VALID` yang dihitung M1/M2/S dan masuk ranking. Incomplete/Invalid tetap ditampilkan dengan statusnya.

## 12. Pemetaan 6 Materi RPS ke Fungsi Nyata

| Materi RPS | Penerapan nyata (fungsi/modul) | Bukti yang direncanakan |
|---|---|---|
| Sorting manual (Selection Sort) | Urutkan ranking berdasarkan S desc; opsi urut by ID | Fungsi `selectionSort` di `src/sort.cpp`, dipanggil menu ranking |
| Searching manual (Linear Search) | Cari koleksi by ID / by judul (substring/case-insensitive) | Fungsi `linearSearch` di `src/search.cpp`, menu cari |
| Pointer | Passing by pointer untuk update/swap record, pointer ke node linked list, pointer ke array hasil | Parameter `Record*`, `Node*`, swap via pointer |
| Linked List manual | Penyimpanan utama record sebagai singly linked list (node+next) untuk CRUD dinamis | `struct Node`, insert/delete/traverse di `src/linked_list.cpp` |
| Stack LIFO manual | Riwayat aksi (add/update/delete) untuk undo; push saat aksi, pop saat undo | `struct Stack` array/manual di `src/stack.cpp`, menu undo |
| Call Stack (fungsi bertingkat) | Rantai pemanggilan: `menuHitung()` → `hitungS()` → `hitungM1()/hitungM2()` → `skorIndikator()` | Jejak call stack di kode & laporan demo |

## 13. Risiko & Mitigasi
- Big Pickle limit/tersediaan gratis → FULL STOP, simpan progres di `PROGRESS.md`.
- Salah normalisasi/rentang nol → aturan `max==min` = 50 + uji batas.
- Data non-VALID masuk ranking → filter ketat status VALID.
- Kebocoran kredensial → audit file sebelum commit; tidak simpan secret.
- Klaim palsu build/test → hanya lapor PASS/FAIL/NOT RUN dengan bukti.

## 14. Batasan
- Simulasi akademik UAS; bukan kebijakan resmi perpustakaan, bukan standar mutu buku.
- Dataset sintetis, deterministik, 30 record.
- Console app; demo web statis hanya cermin logika untuk tampilan.

## 15. Acceptance Criteria
- [ ] Tepat 30 record sintetis, seed 42, reproducible.
- [ ] Bobot M1/M2 sesuai tabel (total 100% per modul), formula S benar.
- [ ] 6 materi RPS terimplementasi manual & terdemonstrasi.
- [ ] Status VALID/DATA_INCOMPLETE/INVALID diterapkan; non-VALID tidak diranking.
- [ ] Build C++17 sukses (`g++`), test dijalankan dan dicatat PASS/FAIL/NOT RUN.
- [ ] `PROJECT_SPEC.md`, `AGENTS.md`, `PROGRESS.md` lengkap dan konsisten.
- [ ] Tidak ada secret/data pribadi di repo.
