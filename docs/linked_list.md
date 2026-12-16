# Tahap 04 — Pointer, Linked List Manual, CRUD (K09)

## Struktur
- `Candidate` (`src/model.h`): record koleksi (field K09 + status + slot skor).
- `Node` (`src/linked_list.h`): `Candidate data; Node* next;` (singly linked list manual).
- `Node* head`: pointer ke node pertama; `head == nullptr` berarti list kosong.

## Pointer & memori (konseptual)
- `head` menyimpan alamat node pertama. Setiap `Node::next` menyimpan alamat node berikutnya atau `nullptr` (akhir list).
- Akses data via pointer: `head->data.id` (dereference `head`). Sebelum dereference selalu cek `!= nullptr`.
- `insertBack/insertFront` memakai `new Node(...)` (alokasi heap) dan mengembalikan pointer node baru.
- `deleteById` mengubah pointer: kasus head (`head = head->next`) atau tengah/akhir (`prev->next = cur->next`), lalu `delete cur; cur=nullptr;` untuk mencegah dangling pointer/double free.
- `clearList` menelusuri semua node: simpan `next`, `delete head`, maju ke `next`; akhirnya `head=nullptr` (mencegah memory leak).
- `updateById`/`findById` mengembalikan/memakai pointer node yang ditemukan; tidak mengalokasi memori baru.
- Mutasi head memakai referensi pointer (`Node*& head`) agar pemanggil melihat head terbaru.

## Traversal
- Pola: `Node* cur = head; while (cur != nullptr) { proses(cur->data); cur = cur->next; }`
- Digunakan pada: `countNodes`, `displayList`, `findById`, `saveCsv`, `insertBack` (mencari tail).

## CRUD
- Create: `insertBack`/`insertFront` (tolak ID duplikat oleh caller via `idExists`).
- Read: `displayList` (traverse), `findById` (linear by ID).
- Update: `updateById` (ID tetap).
- Delete: `deleteById` (awal/tengah/akhir), aman untuk list kosong/tidak ketemu.
- Load CSV: `loadCsv` parse+validasi per baris; baris gagal parse/duplikat dilaporkan (nomor baris) dan di-skip (tidak ada record parsial masuk list). `clearFirst=true` untuk muat ulang bersih.
- Save CSV: `saveCsv` tulis header + semua node.

## Validasi (tahap ini)
- Field wajib kosong/"N/A"/"-" → `DATA_INCOMPLETE`.
- Kategori tak dikenal / rentang salah (tahun 1900-2026, eksemplar>=0, level 0-4, freq>=0) → `INVALID`.
- ID duplikat ditolak saat insert/load.

## Kompleksitas
| Operasi | Waktu | Ruang tambahan | Catatan |
|---|---:|---:|---|
| insertFront | O(1) | O(1) | |
| insertBack | O(n) | O(1) | karena singly list tanpa tail pointer |
| findById / idExists | O(n) | O(1) | linear scan |
| updateById | O(n) | O(1) | cari lalu assign |
| deleteById | O(n) | O(1) | cari prev+cur |
| countNodes / displayList / traverse | O(n) | O(1) | |
| clearList | O(n) | O(1) | hapus semua node |
| loadCsv (m baris, cek duplikat) | O(m*n) | O(m) node | n tumbuh; cukup untuk 30 record |
| saveCsv | O(n) | O(1) | |

## Bukti uji
- `tests/test_linked_list.cpp`: 51 PASS, 0 FAIL (list kosong, 1 node, banyak node, duplikat, ID tak ditemukan, delete awal/tengah/akhir/semua, load CSV 30, reload duplikat, bad-line parse, save-reload, clear). Log: `logs/test_linked_list.log`.
- Smoke app: `logs/smoke_crud.log`.
