# Panduan Demo K09

## A. Program C++17 (implementasi utama)

```sh
g++ -std=c++17 -Wall -Wextra -pedantic src/main.cpp src/linked_list.cpp src/algorithms.cpp src/stack.cpp -o src/k09_app
./src/k09_app
```

Menu yang relevan untuk demonstrasi:

1. Tambah data + validasi status.
2. Ubah data.
3. Hapus data.
4. Tampilkan seluruh data.
5. Ranking prioritas (Selection Sort manual).
6. Hitung M1/M2/S (call stack bertingkat).
7. Cari berdasarkan ID/kategori/judul (Linear Search manual).
8. Lihat statistik.
12. Undo aksi terakhir (Stack LIFO manual).
0. Keluar/ Simpan.

Input contoh:

- ID `K09-015`, kategori `Referensi`, judul `Ensiklopedia...` → `VALID`.
- Kategori `Komik` → `INVALID`.
- Judul dikosongkan atau diisi `N/A` → `DATA_INCOMPLETE`.

## B. Demo web statis

Sumber: `web/index.html`, `web/style.css`, `web/app.js`, `web/data.js`. Salinan Pages: `docs/` dengan nama yang sama.

Menjalankan lokal (opsional, hanya static server):

```sh
python3 -m http.server 8000 --directory web
```

Buka `http://localhost:8000/`. Jika `python3` tidak tersedia, buka `web/index.html` langsung di browser; pastikan `data.js` dan `app.js` satu folder.

Yang bisa dicoba:

- Klik **Hitung ulang & ranking**: urutan S menurun, lalu M1, lalu ID.
- Mode pencarian `id`, `kategori`, atau `judul`, lalu **Cari**.
- Form **Tambah & validasi**: hasil `VALID`, `DATA_INCOMPLETE`, atau `INVALID` muncul di kolom status dan pesan.
- **Reset ke 30 data sintetis** mengembalikan kondisi awal.

Batasan demo:

- Tidak mengeksekusi binary C++17.
- Pointer, linked list, dan Stack LIFO hanya ada di implementasi C++17.
- Render/interaksi browser sungguhan belum diverifikasi di lingkungan kerja; status `NOT RUN`.

## C. Regenerasi data web

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tools/export_web_data.cpp src/linked_list.cpp -o tools/export_web_data
./tools/export_web_data web/data.js data/dataset_synthetic.csv
cp web/data.js docs/data.js
```

`web/data.js` berasal dari 30 record CSV yang sama dengan program C++17. Jangan mengubahnya manual tanpa memperbarui CSV dan bukti paritas.

## D. Uji paritas logika

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tools/test_vectors.cpp src/linked_list.cpp src/algorithms.cpp -o tools/test_vectors
./tools/test_vectors > logs/test_vectors_cpp.txt
node tests/web_parity.test.js > logs/test_vectors_web.txt
diff -u logs/test_vectors_cpp.txt logs/test_vectors_web.txt
node --check web/app.js && node --check web/data.js
```

`diff` kosong berarti 5 vektor + ranking + 3 pencarian identik. Detail di `TEST_PARITY.md`.

## E. Publikasi

Repo belum di-push dan Pages belum dipublish.Sebelum publikasi wajib:

1. Persetujuan eksplisit repository boleh publik dan Pages boleh dipublish.
2. Audit secret/kredensial/data pribadi.
3. Verifikasi URL demo tanpa login setelah deploy.

Catat hasil di `WEB_DEMO_URL.txt` dan `PROGRESS.md`. Jika izin/akses tidak tersedia, catat `PUBLISH_BLOCKED`/`DEPLOY_BLOCKED`; jangan mencari jalan pintas berbayar.
