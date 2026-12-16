# TEST_PARITY — C++17 vs Demo Web Statis K09

Demo web adalah HTML/CSS/JavaScript statis, bukan eksekusi binary C++17. C++17 tetap menjadi implementasi utama. Pengujian berikut membandingkan **logika** (rumus, status, ranking, pencarian) menggunakan test vector yang sama.

## Perintah yang dijalankan

```
g++ -std=c++17 -Wall -Wextra -pedantic tools/test_vectors.cpp src/linked_list.cpp src/algorithms.cpp -o tools/test_vectors
./tools/test_vectors > logs/test_vectors_cpp.txt
node tests/web_parity.test.js > logs/test_vectors_web.txt
diff -u logs/test_vectors_cpp.txt logs/test_vectors_web.txt > logs/parity_diff.log
node --check web/app.js && node --check web/data.js
```

Hasil aktual: build C++ exit 0 (`logs/build_test_vectors.log`),diff exit 0 dengan `logs/parity_diff.log` kosong, syntax JS exit 0 (`logs/web_syntax.log`). Node v24.22.2. **LOGIC_PARITY=PASS**.

## Test vector

| ID | Input/kasus | C++17 | Web (Node) | Status |
|---|---|---|---|---|
| V1 | `K09-002`, boundary atas (M1 rubrik penuh) | M1=85.00, M2=100.00, S=92.50, `VALID` | sama | PASS |
| V2 | `K09-001`, boundary bawah | M1=30.00, M2=0.00, S=15.00, `VALID` | sama | PASS |
| V3 | `K09-018`, outlier eksemplar | M1=76.94, M2=35.49, S=56.22, `VALID` | sama | PASS |
| V4 | `X1`, kategori `Komik` | M1=0.00, M2=0.00, S=0.00, `INVALID`, alasan `kategori tidak dikenal` | sama | PASS |
| V5 | `I1`, judul kosong | M1=0.00, M2=0.00, S=0.00, `DATA_INCOMPLETE`, alasan `field wajib kosong/N/A` | sama | PASS |

## Pencarian dan ranking

| Kasus | Hasil aktual C++ = Web | Status |
|---|---|---|
| Ranking top-5 (Selection Sort manual) | `K09-002,K09-003,K09-006,K09-013,K09-023` | PASS |
| Linear Search ID `K09-015` | count=1, `K09-015` | PASS |
| Linear Search kategori `Referensi` | count=3, `K09-002,K09-006,K09-018` | PASS |
| Linear Search judul `Ensiklopedia` | count=3, `K09-002,K09-006,K09-018` | PASS |

Bukti lengkap: `logs/test_vectors_cpp.txt`, `logs/test_vectors_web.txt`, `logs/parity_diff.log`.

## Yang belum diuji

- Render DOM/interaksi klik di browser sungguhan: **NOT RUN** (tidak ada browser/headless browser di lingkungan ini). File statis sudah disiapkan di `web/` dan disalin ke `docs/` untuk GitHub Pages, tetapi tampilan browser belum diverifikasi.
- URL GitHub Pages: **NOT VERIFIED** sampai deploy disetujui dan diuji tanpa login. Lihat `WEB_DEMO_URL.txt`.

## Catatan kesetaraan

- Rumus web: BENEFIT `100*(x-min)/(max-min)`, COST `100*(max-x)/(max-min)`, `max==min → 50`, level `25*level`, kategori 80/100/40/30/20.
- Agregasi web: M1 `50/20/15/15`, M2 `50/30/20`, `S=0.50M1+0.50M2`; presisi internal tidak dibulatkan sebelum agregasi; tampilan 2 desimal.
- Status kosong/`N/A` → `DATA_INCOMPLETE`; kategori/rentang di luar definisi → `INVALID`; keduanya tidak masuk ranking.
- Sorting dan searching di web memakai loop manual, bukan `Array.sort()`/`Array.find()`.
