# Pemetaan 6 Materi RPS ke Implementasi Nyata

Mapping ini memperbarui rencana di `PROJECT_SPEC.md` ke struktur file aktual hasil integrasi. Bukti mengacu pada file, fungsi, dan log yang benar-benar dijalankan.

| Materi RPS | File/fungsi aktual | Penerapan nyata | Bukti |
|---|---|---|---|
| Sorting manual (Selection Sort) | `src/algorithms.cpp`: `selectionSortRanking`, `better` | Mengurutkan `vector<Candidate>` VALID berdasarkan S menurun, lalu M1 menurun, lalu ID menaik. Tidak memakai `std::sort`. | `tests/test_algorithms.log` 32/0; `tests/test_integration.log` 19/0; `logs/test_vectors_cpp.txt` baris `ranking;...` |
| Searching manual (Linear Search) | `src/algorithms.cpp`: `linearSearchById`, `linearSearchByKategori`, `linearSearchByJudul`, `containsIgnoreCase` | Traversal linked list/node satu per satu; judul substring case-insensitive. Tidak memakai `std::find`. | `tests/test_algorithms.log`; `logs/test_vectors_cpp.txt` tiga baris `search;...` |
| Pointer | `src/linked_list.h/.cpp`, `src/algorithms.h/.cpp`, `src/stack.cpp` | `Node*`, `Node*&`, pointer ke `Stack`, array manual `Node* data[STACK_CAPACITY]`, update/swap dan traversal memakai pointer. | `tests/test_linked_list.log` 51/0; `tests/test_stack.log` 131/0 |
| Linked List manual | `src/linked_list.h/.cpp`: `struct Node`, `insertSorted`, `updateById`, `deleteById`, `clearList`, `loadCsv` | Penyimpanan utama 30 record sebagai singly linked list; CRUD dinamis tanpa `std::list`. | `tests/test_linked_list.log`; `logs/validate_run.log` 30 record |
| Stack LIFO manual | `src/stack.h/.cpp`: `push`, `pop`, `isEmpty`, `isFull` | Riwayat aksi ADD/UPDATE/DELETE; menu 12 `UNDO` mem-pop aksi terakhir. Struktur `Stack` berbasis array manual, bukan `std::stack`. | `docs/stack_filehandling.md`; `logs/test_stack.log`; `logs/smoke_stack.log` |
| Call Stack (fungsi bertingkat) | `src/main.cpp`: `menuHitung` → `hitungS` → `hitungM1`/`hitungM2` → `skorIndikator`/`buildContext` → `normalisasiBenefit`/`normalisasiCost`/`skorLevel` | Rantai pemanggilan nyata saat menu 6 dijalankan; konteks normalisasi dihitung sebelum skor. | `src/main.cpp:225-269`; `docs/integration_notes.md`; `logs/smoke_testplan.log` |

## Catatan

- `tools/test_vectors.cpp` dan `tests/web_parity.test.js` membuktikan enam materi yang dapat dicerminkan di web (sorting, searching, dan call stack lewat `computeScores`). Pointer, linked list, dan Stack LIFO tetap diimplementasikan penuh di C++17.
- `web/app.js` memakai `selectionSortRanking`, `linearSearch*`, dan `computeScores` sebagai padanan logika; tidak memakai `Array.sort()`/`Array.find()`.
- Demo web tidak menggantikan program C++17 dan tidak mengklaim render browser terverifikasi. Status browser: `NOT RUN` karena tidak tersedia browser/headless browser di lingkungan ini.
