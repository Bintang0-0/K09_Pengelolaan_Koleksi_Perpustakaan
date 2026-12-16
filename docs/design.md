# Desain — K09 Pengelolaan Koleksi Perpustakaan

## 1. IPO Keseluruhan
| Input | Proses | Output |
|---|---|---|
| File CSV 30 record (atau generator seed 42), pilihan menu, input CRUD/cari | Load/validasi → normalisasi indikator → hitung M1/M2/S → sort/search/undo → simpan | Tabel record+status+skor (2 desimal), ranking VALID, hasil cari, file CSV, log aksi |

## 2. IPO Per Modul

### M1 — Koleksi (bobot 100%)
| Indikator | Bobot | Arah | Input | Proses konversi | Output |
|---|---:|---|---|---|---|
| Kategori buku | 50% | CATEGORY | string kategori | mapping: Buku teks=80, Referensi=100, Fiksi=40, Majalah=30, Lainnya=20; tak dikenal → DATA_INCOMPLETE/INVALID | skor 0-100 |
| Kebaruan terbit | 20% | BENEFIT | tahun (int) | `100*(x-min)/(max-min)`, max==min→50 | skor 0-100 |
| Kelangkaan koleksi | 15% | COST | eksemplar (int) | `100*(max-x)/(max-min)`, max==min→50 | skor 0-100 |
| Kondisi fisik | 15% | BENEFIT | level 0-4 | ordinal: 0→0,1→25,2→50,3→75,4→100; luar rentang→INVALID | skor 0-100 |

`M1 = 0.50*kategori + 0.20*kebaruan + 0.15*kelangkaan + 0.15*kondisi`

### M2 — Peminjaman (bobot 100%)
| Indikator | Bobot | Arah | Input | Proses konversi | Output |
|---|---:|---|---|---|---|
| Frekuensi peminjaman | 50% | BENEFIT | kali/periode (int) | `100*(x-min)/(max-min)`, max==min→50 | skor 0-100 |
| Tren permintaan | 30% | BENEFIT | % perubahan (double, boleh negatif) | `100*(x-min)/(max-min)`, max==min→50 | skor 0-100 |
| Tingkat kebutuhan | 20% | URGENCY | level 0-4 | ordinal: 0→0,1→25,2→50,3→75,4→100 (=BENEFIT) | skor 0-100 |

`M2 = 0.50*frekuensi + 0.30*tren + 0.20*kebutuhan`

### Skor Akhir
`S = 0.50*M1 + 0.50*M2` (hanya untuk record VALID). Tampilkan 2 desimal, simpan presisi internal (double).

## 3. Struktur Data

```cpp
enum class Status { VALID, DATA_INCOMPLETE, INVALID };

struct Candidate {
    std::string id;           // K09-001..030
    std::string judul;        // fiktif
    // M1
    std::string kategori;     // Buku teks/Referensi/Fiksi/Majalah/Lainnya
    int tahunTerbit;          // tahun
    int eksemplar;            // jumlah eksemplar
    int kondisiFisik;         // level 0-4
    // M2
    int frekuensiPinjam;      // kali/periode
    double trenPermintaan;    // % perubahan (boleh negatif)
    int tingkatKebutuhan;     // level 0-4
    // hasil
    Status status;
    std::string alasanStatus; // penjelasan singkat
    double skorKategori, skorKebaruan, skorKelangkaan, skorKondisi;
    double skorFrekuensi, skorTren, skorKebutuhan;
    double m1, m2, s;
};

struct Node {
    Candidate data;
    Node* next;               // pointer ke node berikutnya (linked list manual)
};

struct StackAction {          // untuk Stack LIFO manual
    std::string type;         // "ADD","UPDATE","DELETE"
    Candidate before;         // snapshot sebelum (untuk undo)
    Candidate after;
};
```

Catatan pointer/linked list:
- Linked list singly: `Node* head` sebagai penyimpanan utama; CRUD memanipulasi pointer `next`.
- Fungsi menerima `Node*`/`Node**`/`Node*&` untuk mutasi; swap ranking memakai pointer/penukaran data via pointer.
- Traversal selalu via pointer `cur = cur->next` sampai `nullptr`.

## 4. Menu Aplikasi (console)
1. Muat/Generate dataset (30 record, seed 42)
2. Tampilkan semua data
3. Tambah record (CRUD)
4. Ubah record (CRUD)
5. Hapus record (CRUD)
6. Hitung skor M1/M2/S (semua VALID)
7. Ranking (Selection Sort desc by S, VALID saja)
8. Cari (Linear Search by ID / judul)
9. Undo aksi terakhir (Stack LIFO)
10. Simpan ke CSV
0. Keluar

## 5. Validasi & Error Handling
- Field wajib kosong/"N/A"/"-" → `DATA_INCOMPLETE` (bukan 0).
- Tahun di luar rentang wajar (mis. <1900 atau >2026) → `INVALID`.
- Eksemplar < 0 → `INVALID`; 0 valid secara nilai tapi tetap dievaluasi COST.
- Level kondisi/kebutuhan bukan 0-4 atau non-integer → `INVALID`.
- Kategori tidak ada di mapping → `INVALID` (dicatat alasannya).
- Frekuensi < 0 → `INVALID`; tren non-numerik → `DATA_INCOMPLETE`/`INVALID`.
- Duplikat ID → tolak saat tambah.
- File tidak ditemukan/gagal baca → pesan error, tidak crash.
- Input menu non-numerik → clear buffer, minta ulang.
- Record non-VALID: tampilkan dengan status/alasan, lewati perhitungan/ranking.

## 6. Pseudocode

### 6.1 Alur Utama
```
MAIN():
  head <- NULL; stack <- empty; loaded <- false
  LOOP:
    tampilkan menu; baca pilihan
    SWITCH pilihan:
      1: head <- loadOrGenerate("data/koleksi.csv", seed=42); loaded<-true
      2: tampilkanList(head)
      3: rec <- inputRecord(); if validasi(rec): pushUndo(ADD,rec); insertNode(head,rec)
      4: id <- input(); node <- linearSearchById(head,id); if node: pushUndo(UPDATE,node.data); update(node)
      5: id <- input(); node <- linearSearchById(head,id); if node: pushUndo(DELETE,node.data); deleteNode(head,id)
      6: hitungSemuaSkor(head)   // call stack: hitungS->hitungM1/M2->skorIndikator
      7: ranking(head)            // selection sort desc S, VALID only
      8: cari(head)               // linear search
      9: undo(head, stack)
     10: saveCSV(head)
      0: break
```

### 6.2 Validasi Record
```
VALIDASI(rec):
  if adaFieldKosong(rec): rec.status<-DATA_INCOMPLETE; return
  if kategori not in {Buku teks,Referensi,Fiksi,Majalah,Lainnya}: rec.status<-INVALID; return
  if tahun<1900 or tahun>2026: rec.status<-INVALID; return
  if eksemplar < 0: rec.status<-INVALID; return
  if kondisiFisik < 0 or kondisiFisik > 4: rec.status<-INVALID; return
  if frekuensiPinjam < 0: rec.status<-INVALID; return
  if tingkatKebutuhan < 0 or tingkatKebutuhan > 4: rec.status<-INVALID; return
  rec.status<-VALID
```

### 6.3 Konversi Skor
```
SCORE_BENEFIT(x, min, max): if max==min: return 50; return 100*(x-min)/(max-min)
SCORE_COST(x, min, max):    if max==min: return 50; return 100*(max-x)/(max-min)
SCORE_URGENCY(x, min, max): return SCORE_BENEFIT(x,min,max)
SCORE_LEVEL_0_4(v):         return v*25.0  // 0,25,50,75,100
SCORE_KATEGORI(k):          map k -> {Buku teks:80, Referensi:100, Fiksi:40, Majalah:30, Lainnya:20}
```

### 6.4 Hitung Skor (Call Stack)
```
HITUNG_SEMUA(head):
  kumpulkan min/max dari record VALID untuk: tahun, eksemplar, frekuensi, tren
  FOR each node VALID: HITUNG_S(node.data, ctxMinMax)

HITUNG_S(rec, ctx):            // level 1
  rec.m1 <- HITUNG_M1(rec, ctx)  // level 2
  rec.m2 <- HITUNG_M2(rec, ctx)
  rec.s  <- 0.50*rec.m1 + 0.50*rec.m2

HITUNG_M1(rec, ctx):           // level 3
  rec.skorKategori  <- SCORE_KATEGORI(rec.kategori)
  rec.skorKebaruan  <- SCORE_BENEFIT(rec.tahun, ctx.minTahun, ctx.maxTahun)
  rec.skorKelangkaan<- SCORE_COST(rec.eksemplar, ctx.minEks, ctx.maxEks)
  rec.skorKondisi   <- SCORE_LEVEL_0_4(rec.kondisiFisik)
  return 0.50*rec.skorKategori + 0.20*rec.skorKebaruan + 0.15*rec.skorKelangkaan + 0.15*rec.skorKondisi

HITUNG_M2(rec, ctx):
  rec.skorFrekuensi <- SCORE_BENEFIT(rec.frekuensi, ctx.minF, ctx.maxF)
  rec.skorTren      <- SCORE_BENEFIT(rec.tren, ctx.minTren, ctx.maxTren)
  rec.skorKebutuhan <- SCORE_LEVEL_0_4(rec.tingkatKebutuhan)
  return 0.50*rec.skorFrekuensi + 0.30*rec.skorTren + 0.20*rec.skorKebutuhan
```
Rantai call stack (terdalam): `main -> menuHitung -> hitungSemua -> hitungS -> hitungM1 -> scoreBenefit/scoreCost/...`

### 6.5 Selection Sort (Ranking desc by S)
```
SELECTION_SORT_DESC(arr, n):   // arr = array pointer/Copy record VALID
  FOR i from 0 to n-2:
    maxIdx <- i
    FOR j from i+1 to n-1:
      if arr[j].s > arr[maxIdx].s: maxIdx <- j
    if maxIdx != i: SWAP(arr[i], arr[maxIdx])  // swap via pointer/temp
```

### 6.6 Linear Search
```
LINEAR_SEARCH_BY_ID(head, key):
  cur <- head
  WHILE cur != NULL:
    if cur.data.id == key: return cur
    cur <- cur.next
  return NULL

LINEAR_SEARCH_BY_JUDUL(head, keyword): // kembalikan semua yang cocok
  cur <- head; found <- false
  WHILE cur != NULL:
    if containsIgnoreCase(cur.data.judul, keyword): print cur.data; found<-true
    cur <- cur.next
  if not found: print "tidak ditemukan"
```

### 6.7 Stack LIFO (Undo)
```
PUSH(stack, action): if stack.top < MAX: stack.top++; stack.items[top]=action
POP(stack): if stack.top >= 0: a<-stack.items[top]; stack.top--; return a; else: "kosong"
UNDO(head, stack):
  a <- POP(stack)
  if a.type=="ADD": deleteNode(head, a.after.id)
  if a.type=="DELETE": insertNode(head, a.before)
  if a.type=="UPDATE": replaceNode(head, a.before.id, a.before)
```

### 6.8 File Handling
```
SAVE_CSV(head, path): tulis header + setiap node sebagai baris CSV
LOAD_CSV(path): baca baris, parse, validasi, bangun linked list; return head
```

## 7. Aturan Ranking
- Hanya record `VALID` yang masuk ranking.
- Urut berdasarkan `S` descending (Selection Sort manual).
- Tie-breaker: M2 desc, lalu M1 desc, lalu ID asc (deterministik).
- Tampilkan rank, ID, judul, M1, M2, S (2 desimal), status.

## 8. Kompleksitas
| Operasi | Struktur/Algoritma | Waktu | Ruang | Keterangan |
|---|---|---|---|---|
| Selection Sort | array n record VALID | O(n^2) | O(1) tambahan (in-place swap) | dua loop bersarang |
| Linear Search | linked list / array | O(n) | O(1) | scan satu per satu |
| Traversal linked list | singly linked list | O(n) | O(1) | kunjungi tiap node |
| Insert head/tail (diketahui) | linked list | O(1)/O(n) | O(1) | O(n) jika cari tail |
| Delete by ID | linked list | O(n) | O(1) | cari node + relink |
| Push/Pop/Peek stack | array stack (top index) | O(1) | O(n) kapasitas | LIFO, tanpa geser |
| Hitung skor semua | loop record | O(n) | O(1) | +1 pass kumpul min/max |

## 9. Flowchart (Mermaid)

### 9.1 Alur Utama
```mermaid
flowchart TD
    A([Mulai]) --> B[Init: head=NULL, stack kosong]
    B --> C{Pilih menu}
    C -->|1 Load/Generate| D[Load CSV / generate 30 data seed 42]
    C -->|2 Tampil| E[Traversal linked list & tampilkan]
    C -->|3 Tambah| F[Input & validasi -> insert node + push stack]
    C -->|4 Ubah| G[Cari ID -> update + push stack]
    C -->|5 Hapus| H[Cari ID -> delete + push stack]
    C -->|6 Hitung| I[Hitung M1/M2/S record VALID]
    C -->|7 Ranking| J[Selection sort desc S -> tampilkan]
    C -->|8 Cari| K[Linear search ID/judul -> tampilkan]
    C -->|9 Undo| L[Pop stack -> kembalikan keadaan]
    C -->|10 Simpan| M[Simpan CSV]
    C -->|0 Keluar| Z([Selesai])
    D --> C
    E --> C
    F --> C
    G --> C
    H --> C
    I --> C
    J --> C
    K --> C
    L --> C
    M --> C
```

### 9.2 Input & Validasi
```mermaid
flowchart TD
    A([Input record]) --> B{Field wajib kosong?}
    B -->|Ya| C[status = DATA_INCOMPLETE]
    B -->|Tidak| D{Rentang/kategori valid?}
    D -->|Tidak| E[status = INVALID + alasan]
    D -->|Ya| F[status = VALID]
    C --> G([Simpan record])
    E --> G
    F --> G
```

### 9.3 Hitung Skor (Call Stack)
```mermaid
flowchart TD
    A([hitungSemua]) --> B[Kumpulkan min/max indikator numerik dari record VALID]
    B --> C{Ada node VALID berikutnya?}
    C -->|Ya| D[hitungS(rec,ctx)]
    D --> E[hitungM1: skorKategori+kebaruan+kelangkaan+kondisi]
    D --> F[hitungM2: skorFrekuensi+tren+kebutuhan]
    E --> G[M1 = sigma bobot*skor]
    F --> H[M2 = sigma bobot*skor]
    G --> I[S = 0.50*M1 + 0.50*M2]
    H --> I
    I --> C
    C -->|Tidak| J([Selesai])
```

### 9.4 Sorting / Ranking
```mermaid
flowchart TD
    A([Ranking]) --> B[Kumpulkan record VALID ke array]
    B --> C[Selection Sort desc S]
    C --> D{i < n-1?}
    D -->|Ya| E[maxIdx=i; j=i+1]
    E --> F{j < n?}
    F -->|Ya| G{S[j] > S[maxIdx]?}
    G -->|Ya| H[maxIdx=j]
    G -->|Tidak| I[j++]
    H --> I --> F
    F -->|Tidak| J[swap arr[i], arr[maxIdx]; i++]
    J --> D
    D -->|Tidak| K[Tampilkan ranking + S 2 desimal]
    K --> L([Selesai])
```

### 9.5 Searching
```mermaid
flowchart TD
    A([Cari]) --> B{Mode: ID / Judul?}
    B -->|ID| C[cur=head]
    C --> D{cur == NULL?}
    D -->|Ya| E[Tidak ditemukan]
    D -->|Tidak| F{cur.id == key?}
    F -->|Ya| G[Tampilkan record]
    F -->|Tidak| H[cur=cur.next] --> D
    B -->|Judul| I[cur=head; scan semua]
    I --> J{cocok substring?}
    J -->|Ya| K[Tampilkan; lanjut]
    J -->|Tidak| L[lanjut]
    K --> M{cur.next?}
    L --> M
    M -->|Ya| I
    M -->|Tidak| N([Selesai])
```

### 9.6 Penyimpanan (Save/Load)
```mermaid
flowchart TD
    A([Save/Load]) --> B{Operasi}
    B -->|Save| C[Buka file CSV tulis]
    C --> D[Tulis header]
    D --> E[Traversal linked list]
    E --> F{cur != NULL?}
    F -->|Ya| G[Tulis baris CSV] --> H[cur=cur.next] --> F
    F -->|Tidak| I[Tutup file]
    B -->|Load| J[Buka file CSV baca]
    J --> K{file ada?}
    K -->|Tidak| L[Error: file tidak ditemukan]
    K -->|Ya| M[Baca baris demi baris]
    M --> N[Parse + validasi + buat Node]
    N --> O[Append ke linked list]
    O --> P{baris habis?}
    P -->|Tidak| M
    P -->|Ya| Q([List siap])
```
