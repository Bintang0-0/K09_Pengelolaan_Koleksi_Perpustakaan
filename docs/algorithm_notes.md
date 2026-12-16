# Catatan Algoritma — K09 Pengelolaan Koleksi Perpustakaan

## 1. Tujuan
Dokumen ini menjelaskan implementasi manual Sorting (Selection Sort), Searching (Linear Search), dan Call Stack runtime pada tahap 05. Semua algoritma ditulis tanpa `std::sort`, `std::find`, `std::list`, atau `std::stack`.

## 2. Selection Sort manual — ranking

### Pseudocode
```
SELECTION_SORT_RANKING(data):
  for i = 0 .. n-2:
    best = i
    for j = i+1 .. n-1:
      if LEBIH_BAIK(data[j], data[best]): best = j
    if best != i: SWAP(data[i], data[best])   // tukar seluruh record via temp
```

### Tie-break (sesuai prompt tahap 05)
1. `S` menurun (skor akhir lebih besar lebih dulu).
2. Jika `S` sama: `M1` menurun.
3. Jika masih sama: `ID` menaik (lexicographic).

Implementasi: `rankingLebihBaik()` dan `selectionSortRanking()` di `src/algorithms.cpp`.

### Trace singkat (skor seri)
Input: `(C, S=75, M1=60)`, `(A, S=75, M1=80)`, `(B, S=75, M1=60)`.

- i=0: best=0 → j=1 A lebih baik (M1 80>60) → best=1 → j=2 B tidak lebih baik → swap A ke posisi 0.
- i=1: best=1 (C) → j=2 B: S/M1 sama, ID `K09-002` < `K09-003` → best=2 → swap.
- Hasil: A, B, C.

### Kompleksitas
- Waktu: O(n^2) untuk seluruh pass (best case tetap O(n^2) karena Rajangan dalam tetap dijalankan).
- Ruang: O(1) tambahan untuk variabel `best`/`temp` (array ranking sendiri O(n)).

## 3. Linear Search manual

### Pseudocode
```
LINEAR_SEARCH_BY_ID(head, id):
  cur = head
  while cur != NULL:
    if cur.data.id == id: return cur       // pointer ke node
    cur = cur.next
  return NULL

LINEAR_SEARCH_BY_ATRIBUT(head, field, key):
  hasil = []
  cur = head
  while cur != NULL:
    if cocok(cur.data.<field>, key): hasil.push(cur)
    cur = cur.next
  return hasil
```

Atribut domain yang diuji: `kategori` (pencocokan eksak) dan `judul` (substring case-insensitive manual, tanpa regex/STL find).

### Trace singkat
Linked list: `A(Kategori=Referensi) -> B(Fiksi) -> C(Referensi)`.

- Cari ID `B`: kunjungi A (tidak cocok) → B (cocok) → return pointer B. 2 perbandingan.
- Cari ID `Z`: kunjungi A, B, C → return `nullptr`. 3 perbandingan.
- Cari kategori `Referensi`: kunjungi semua node → hasil `[A, C]`.
- Cari judul `c++` pada `Panduan C++`: cocok di huruf ke-8 (case-insensitive) → hasil 1 record.

### Kompleksitas
- ID: O(n) worst case, O(1) best case (head cocok).
- Kategori/judul: O(n) selalu (harus traversal penuh untuk mengumpulkan semua hasil).
- Ruang: O(1) untuk ID; O(k) untuk `k` hasil atribut.

## 4. Call Stack runtime (nyata, bukan struktur palsu)

Rantai pemanggilan saat memilih menu ranking:

```
main()
  -> menuRanking(head)              // src/main.cpp
     -> showRanking(head)           // src/algorithms.cpp
        -> buildRanking(head)
           -> hitungSemuaSkor(head)
              -> buildScoreContext(head)   // kumpulkan min/max VALID
              -> hitungS(candidate, ctx)    // per record VALID
                 -> hitungM1(c, ctx)
                    -> scoreKategori, scoreBenefit, scoreCost, scoreLevel
                 -> hitungM2(c, ctx)
                    -> scoreBenefit, scoreLevel
           -> selectionSortRanking(vector)
              -> rankingLebihBaik(a, b)
```

### Jejak masuk/keluar (contoh 1 record VALID)
| Fungsi | Masuk | Keluar |
|---|---|---|
| `menuRanking` | `head` pointer ke node pertama | tidak ada return (memanggil `showRanking`) |
| `showRanking` | `head`, `limit=10` | mencetak tabel; return void |
| `buildRanking` | `head` | `vector<Candidate>` berisi record VALID sudah terurut |
| `hitungSemuaSkor` | `head` | jumlah record VALID yang dihitung (`int`) |
| `hitungS` | `Candidate&`, `ScoreContext` | `double s`; mengisi 7 skor indikator + m1/m2/s |
| `hitungM1` / `hitungM2` | `Candidate`, `ScoreContext` | `double` skor modul |
| `selectionSortRanking` | `vector<Candidate>&` | void; vektor terurut in-place |

Ini adalah call stack mesin C++: setiap pemanggilan menambah frame, dan frame keluar saat fungsi kembali. Tidak ada class/struct `CallStack` buatan yang menggantikan mekanisme tersebut.

## 5. Aturan skor pendukung (dipakai sorting)
- Normalisasi min–maks hanya antar record `VALID` dalam dataset yang sama (`buildScoreContext`).
- BENEFIT: `100*(x-min)/(max-min)`; COST: `100*(max-x)/(max-min)`.
- Jika `max == min`: skor indikator = 50 untuk tiap record (pembagian nol dihindari).
- Ordinal level 0–4: `25*level` → 0, 25, 50, 75, 100.
- Kategori: Buku teks=80, Referensi=100, Fiksi=40, Majalah=30, Lainnya=20; tidak dikenal = 0 (record tetap tidak VALID sehingga tidak masuk ranking).
- Presisi internal `double` dipertahankan; tampilan tabel ranking 2 desimal.

## 6. Bukti lokasi kode
| Fungsi | File | Baris (sekitar) |
|---|---|---|
| `scoreBenefit`, `scoreCost`, `scoreLevel`, `scoreKategori` | `src/algorithms.cpp` | 20-48 |
| `buildScoreContext` | `src/algorithms.cpp` | 50-78 |
| `hitungM1`, `hitungM2`, `hitungS`, `hitungSemuaSkor` | `src/algorithms.cpp` | 80-125 |
| `rankingLebihBaik`, `selectionSortRanking`, `buildRanking` | `src/algorithms.cpp` | 127-158 |
| `linearSearchById`, `linearSearchByKategori`, `linearSearchByJudul` | `src/algorithms.cpp` | 160-186 |
| `showRanking` | `src/algorithms.cpp` | 188-215 |
| `menuRanking`, opsi menu 9 | `src/main.cpp` | ~105-160 |
| Test algoritma | `tests/test_algorithms.cpp` | seluruh file |

## 7. Pengujian
Test: `tests/test_algorithms.cpp` mencakup:
- konversi skor (min, tengah, maks, `max==min`, level, kategori);
- sorting: kosong, satu elemen, urutan terbalik, skor seri + tie-break;
- filtering ranking: hanya `VALID`;
- searching: ID found/not found, kategori found/not found, judul case-insensitive;
- call stack: `hitungSemuaSkor` → `hitungS` mengisi skor dan menangani rentang nol;
- integrasi dataset 30 record: 30 VALID terurut menurun.

Perintah dan hasil aktual dicatat di `PROGRESS.md` dan log `logs/test_algorithms.log`.
