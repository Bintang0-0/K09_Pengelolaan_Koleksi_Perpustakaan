# Stack LIFO, riwayat/undo, dan file handling — K09

## 1. Stack data aplikasi (`src/stack.h`, `src/stack.cpp`)
Stack riwayat memakai array tetap `Action items[100]` dengan `top` sebagai indeks elemen teratas.

| Operasi | Kompleksitas | Penjelasan |
|---|---|---|
| `stackInit` / `stackClear` | O(1) | `top = -1` menandakan kosong |
| `stackPush` | O(1) | Menolak saat `top == MAX-1` (overflow dicegah) |
| `stackPop` | O(1) | Mengambil elemen terakhir yang masuk (LIFO) |
| `stackPeek` | O(1) | Melihat teratas tanpa menghapus |
| `stackIsEmpty`, `stackIsFull`, `stackSize` | O(1) | Pemeriksaan batas |

Aksi yang dicatat:
- `ADD(id)` — data baru disimpan di `after`.
- `UPDATE(id)` — data lama di `before`, data baru di `after`.
- `DELETE(id)` — data yang dihapus disimpan di `before`.

`undoLastAction(Node*& head, UndoStack& s, std::string& message)` mem-pop aksi teratas lalu:
- `ADD` → `deleteById` untuk ID tersebut,
- `UPDATE` → `updateById` mengembalikan `before`,
- `DELETE` → `insertBack` mengembalikan `before`.

Jika undo gagal, aksi dikembalikan ke stack agar riwayat tidak hilang. Menu 12 menyediakan lihat riwayat (atas ke bawah), undo terakhir, dan bersihkan riwayat. Riwayat dikosongkan setelah `load` benar-benar mengganti data aktif, karena aksi lama tidak lagi cocok dengan list baru.

Contoh LIFO: `ADD(A)` → `DELETE(B)` → undo mengembalikan `B` lebih dulu, baru setelah itu undo menghapus `A`.

## 2. Perbedaan Stack aplikasi dan Call Stack runtime

| Aspek | Stack aplikasi | Call Stack runtime |
|---|---|---|
| Lokasi | Variasi program buatan sendiri (`UndoStack`) | Bidang memori yang dikelola compiler/OS |
| Isi | `Action` CRUD untuk undo | Frame fungsi: variabel lokal, argumen, alamat kembali |
| Operasi | `stackPush`/`stackPop` eksplisit | Otomatis saat fungsi dipanggil dan kembali |
| Arah | LIFO eksplisit | LIFO implisit |
| Contoh di K09 | `menuDelete` push, `menuRiwayat` pop | `hitungS → hitungM1/M2 → scoreBenefit/scoreKategori` |

Keduanya LIFO, tetapi stack aplikasi menyimpan riwayat aksi pengguna, sedangkan call stack menyimpan keadaan eksekusi fungsi. Keduanya memakai stack manual dalam arti K09 tidak memakai `std::stack` untuk stack aplikasi; call stack tetap merupakan mekanisme pemanggilan fungsi C++.

## 3. CSV dan file handling (`src/linked_list.cpp`)
Format 12 kolom: `id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed`.

- Penulisan memakai quote ganda untuk field mengandung koma atau tanda kutip; tanda kutip dalam field ditulis `""`. Field dengan newline ditolak supaya satu record tetap satu baris.
- `tren_permintaan` ditulis dengan `max_digits10` agar round-trip kembali ke nilai internal yang sama. Skor indikator/M1/M2/S tidak disimpan di CSV karena merupakan turunan; tampilan tetap 2 desimal.
- `saveCsv` menulis ke `<path>.tmp`, memeriksa kondisi stream, lalu `rename` ke path tujuan. Kegagalan tulis/rename menghapus file sementara dan mengembalikan error.

## 4. Load transaksional
`loadCsv` tidak pernah menyentuh linked list aktif sampai seluruh baris selesai diproses:

1. Baca file; gagal buka → lapor `ERROR`, data aktif tidak diubah.
2. Parse setiap baris ke `Candidate` sementara. Baris rusak/field kurang kritis → skip dan catat, bukan memasukkan record parsial. Baris dengan field teks kosong tetap menjadi record `DATA_INCOMPLETE`.
3. Cek duplikat ID terhadap data sementara dan, untuk mode append, terhadap data aktif.
4. Jika pembacaan gagal di tengah (`in.bad()`), data sementara dibersihkan dan data aktif tidak diubah.
5. Hanya setelah loop selesai dan ada baris valid, list aktif diganti (`clearFirst=true`) atau ditambahi (`clearFirst=false`).

Kasus yang ditangani: file tidak ditemukan, file kosong, baris rusak, field kurang, ID duplikat, status `INVALID`/`DATA_INCOMPLETE` dari file, error baca/tulis, dan path tulis tidak valid.

## 5. Bukti uji
- `tests/test_stack.cpp` — push/pop/peek, overflow, LIFO, `actionToString`, undo ADD/UPDATE/DELETE, urutan undo campuran.
- `tests/test_filehandling.cpp` — file hilang/kosong/rusak, duplikat, field kurang, round-trip dengan koma/kutip/presisi, append transaksional, newline dan path tulis gagal.
- Log build dan run: `logs/build_stack.log`, `logs/test_stack.log`, `logs/build_filehandling.log`, `logs/test_filehandling.log`.
- Smoke CLI: `logs/smoke_stack.log`.
