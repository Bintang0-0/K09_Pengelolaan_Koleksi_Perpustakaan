# Integrasi M1/M2, Skor Akhir, dan Menu (Tahap 08)

## Alur terintegrasi

```
main()
  -> menuLoad / menuAdd / menuUpdate / menuDelete / menuSearch / menuSave
  -> menuRanking -> showRanking -> buildRanking -> hitungSemuaSkor -> hitungS -> hitungM1/hitungM2
  -> menuSkorKomponen -> showSkorKomponen -> buildRanking
  -> menuExcluded -> showExcluded
```

Linked list manual (`Node* head`, `Node* next`) menyimpan record. CRUD dan pencarian memakai pointer/traversal manual. Sorting ranking memakai Selection Sort manual; tidak ada `std::sort`, `std::find`, `std::list`, atau `std::stack`.

## Formula final

```
M1 = 0.50*Kategori + 0.20*Kebaruan + 0.15*Kelangkaan + 0.15*Kondisi
M2 = 0.50*Frekuensi + 0.30*Tren + 0.20*Kebutuhan
S  = 0.50*M1 + 0.50*M2
```

Hanya `Status::VALID` yang dihitung dan masuk ranking. Jika status berubah menjadi `DATA_INCOMPLETE`/`INVALID`, semua slot skor dihapus menjadi 0 agar tidak ada skor lama yang ikut diranking.

## Menu konsol

| Opsi | Fungsi | Catatan |
|---:|---|---|
| 1 | Muat CSV | `loadCsv`, default `data/dataset_synthetic.csv` |
| 2 | Tampilkan semua | traversal linked list |
| 3 | Tambah record | `insertBack`, cek duplikat ID |
| 4 | Ubah record | `updateById`, ID tetap |
| 5 | Hapus record | `deleteById` |
| 6 | Cari | Linear Search ID/kategori/judul |
| 7 | Simpan CSV | `saveCsv` |
| 8 | Hitung jumlah node | traversal |
| 9 | Hitung skor & ranking | call stack + Selection Sort manual |
| 10 | Skor komponen | 7 indikator + M1/M2/S, urutan ranking, tampil 2 desimal |
| 11 | Alasan tidak masuk ranking | status + alasan `DATA_INCOMPLETE`/`INVALID` |
| 12 | Riwayat/undo | menu disediakan; implementasi Stack LIFO manual tahap 09 |
| 0 | Keluar | `clearList` sebelum exit |

## Validasi input
- Pilihan nonangka: ditolak, pengguna diminta mengulang.
- Pilihan di luar menu: ditampilkan `Pilihan tidak dikenal`.
- `EOF`: loop berhenti bersih (tidak infinite loop).
- String kosong pada judul/kategori: record ditandai `DATA_INCOMPLETE` (bukan skor 0 diam-diam); ID kosong pada tambah membatalkan aksi.
- List kosong: menu tampil/ranking/komponen/search tidak crash.

## Bukti uji
- `tests/test_integration.cpp`: 19 PASS, 0 FAIL (`logs/test_integration.log`) — mencakup load 30, konteks VALID, S/M1/M2 konsisten, rentang skor 0–100, urutan ranking, tampil komponen, filter non-VALID, alasan status, penghapusan skor lama, list kosong.
- Regresi: linked list 51/0, algoritma 32/0, M1 40/0, M2 45/0.
- Smoke CLI: `logs/smoke_integration.log` (input invalid, pilihan di luar menu, load 30, ranking, komponen, alasan exclusion, menu riwayat, keluar normal).
- Smoke EOF: `logs/smoke_eof.log` (loop berhenti saat stdin habis).
