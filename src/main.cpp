#include "linked_list.h"
#include "algorithms.h"
#include "stack.h"
#include <iostream>
#include <limits>
#include <sstream>

static bool inputSelesai = false;
static UndoStack riwayat;

static void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static int readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        int v = 0;
        if (std::cin >> v) { clearInput(); return v; }
        if (std::cin.eof()) { inputSelesai = true; return 0; }
        clearInput();
        std::cout << "Input tidak valid. Masukkan angka.\n";
    }
}

static double readDouble(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        double v = 0.0;
        if (std::cin >> v) { clearInput(); return v; }
        if (std::cin.eof()) { inputSelesai = true; return 0.0; }
        clearInput();
        std::cout << "Input tidak valid. Masukkan angka.\n";
    }
}

static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) inputSelesai = true;
    return s;
}

static bool isKnownCategory(const std::string& k) {
    return k == "Buku teks" || k == "Referensi" || k == "Fiksi" || k == "Majalah" || k == "Lainnya";
}

static void validateAndSetStatus(Candidate& c) {
    c.alasanStatus.clear();
    auto empty = [](const std::string& s){ return s.empty() || s=="N/A" || s=="-" ; };
    if (empty(c.id) || empty(c.judul) || empty(c.kategori)) { c.status = Status::DATA_INCOMPLETE; c.alasanStatus="field wajib kosong"; return; }
    if (!isKnownCategory(c.kategori)) { c.status = Status::INVALID; c.alasanStatus="kategori tidak dikenal"; return; }
    if (c.tahunTerbit < 1900 || c.tahunTerbit > 2026) { c.status = Status::INVALID; c.alasanStatus="tahun_terbit di luar rentang"; return; }
    if (c.eksemplar < 0) { c.status = Status::INVALID; c.alasanStatus="eksemplar negatif"; return; }
    if (c.kondisiFisik < 0 || c.kondisiFisik > 4) { c.status = Status::INVALID; c.alasanStatus="kondisi_fisik di luar 0-4"; return; }
    if (c.frekuensiPinjam < 0) { c.status = Status::INVALID; c.alasanStatus="frekuensi_pinjam negatif"; return; }
    if (c.tingkatKebutuhan < 0 || c.tingkatKebutuhan > 4) { c.status = Status::INVALID; c.alasanStatus="tingkat_kebutuhan di luar 0-4"; return; }
    c.status = Status::VALID;
}

static Candidate inputCandidate(const std::string& existingId = "") {
    Candidate c;
    if (!existingId.empty()) {
        c.id = existingId;
        std::cout << "ID (tetap): " << c.id << "\n";
    } else {
        c.id = readLine("ID (mis. K09-031): ");
    }
    if (inputSelesai) return c;
    c.judul = readLine("Judul: ");
    if (inputSelesai) return c;
    c.kategori = readLine("Kategori (Buku teks/Referensi/Fiksi/Majalah/Lainnya): ");
    if (inputSelesai) return c;
    if (c.judul.empty() || c.kategori.empty()) {
        std::cout << "Catatan: field kosong akan ditandai DATA_INCOMPLETE.\n";
    }
    c.tahunTerbit = readInt("Tahun terbit (1900-2026): ");
    if (inputSelesai) return c;
    c.eksemplar = readInt("Eksemplar (>=0): ");
    if (inputSelesai) return c;
    c.kondisiFisik = readInt("Kondisi fisik (0-4): ");
    if (inputSelesai) return c;
    c.frekuensiPinjam = readInt("Frekuensi pinjam (>=0): ");
    if (inputSelesai) return c;
    c.trenPermintaan = readDouble("Tren permintaan (% , boleh negatif): ");
    if (inputSelesai) return c;
    c.tingkatKebutuhan = readInt("Tingkat kebutuhan (0-4): ");
    if (inputSelesai) return c;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    validateAndSetStatus(c);
    return c;
}

static void printNode(const Node* n) {
    if (!n) { std::cout << "(tidak ditemukan)\n"; return; }
    const Candidate& c = n->data;
    std::cout << "ID: " << c.id << "\nJudul: " << c.judul << "\nKategori: " << c.kategori
              << "\nTahun: " << c.tahunTerbit << " | Eksemplar: " << c.eksemplar << " | Kondisi: " << c.kondisiFisik
              << "\nFreq: " << c.frekuensiPinjam << " | Tren%: " << c.trenPermintaan << " | Kebutuhan: " << c.tingkatKebutuhan
              << "\nStatus: " << statusToString(c.status);
    if (!c.alasanStatus.empty()) std::cout << " (" << c.alasanStatus << ")";
    std::cout << "\n";
}

static void menuLoad(Node*& head) {
    std::string path = readLine("Path CSV [default data/dataset_synthetic.csv]: ");
    if (inputSelesai) return;
    if (path.empty()) path = "data/dataset_synthetic.csv";
    Node* before = copyList(head);
    LoadReport r = loadCsv(path, head, true);
    bool unchanged = true;
    if (before == nullptr && head == nullptr) unchanged = true;
    else if (before != nullptr && head != nullptr) {
        Node* a = before;
        Node* b = head;
        unchanged = true;
        while (a != nullptr && b != nullptr) {
            if (!sameCandidate(a->data, b->data)) { unchanged = false; break; }
            a = a->next;
            b = b->next;
        }
        if (a != nullptr || b != nullptr) unchanged = false;
    } else unchanged = false;
    if (!unchanged) stackClear(riwayat);
    clearList(before);
    std::cout << "Load " << (r.loaded > 0 ? "selesai" : "gagal")
              << ". Baris data: " << r.totalRows << ", dimuat: " << r.loaded << ", gagal/skip: " << r.failed << "\n";
    if (!r.messages.empty()) std::cout << "Detail:\n" << r.messages;
    std::cout << "Jumlah node di linked list: " << countNodes(head) << "\n";
    if (!stackIsEmpty(riwayat)) std::cout << "Riwayat undo sebelumnya tetap tersimpan.\n";
    else std::cout << "Riwayat undo kosong.\n";
}

static void menuAdd(Node*& head) {
    Candidate c = inputCandidate();
    if (inputSelesai) return;
    if (c.id.empty()) { std::cout << "ID kosong. Batal.\n"; return; }
    if (idExists(head, c.id)) { std::cout << "Gagal: ID duplikat (" << c.id << ").\n"; return; }
    Action a;
    a.type = ActionType::ADD;
    a.after = c;
    a.hasAfter = true;
    if (!stackPush(riwayat, a)) std::cout << "Peringatan: riwayat penuh, aksi tidak dicatat.\n";
    insertBack(head, c);
    std::cout << "Record ditambahkan. Status: " << statusToString(c.status) << ". Total node: " << countNodes(head) << "\n";
}

static void menuUpdate(Node* head) {
    std::string id = readLine("ID yang akan diubah: ");
    if (inputSelesai) return;
    Node* n = findById(head, id);
    if (!n) { std::cout << "ID tidak ditemukan.\n"; return; }
    std::cout << "Data saat ini:\n"; printNode(n);
    Candidate c = inputCandidate(id);
    if (inputSelesai) return;
    Action a;
    a.type = ActionType::UPDATE;
    a.before = n->data;
    a.hasBefore = true;
    a.after = c;
    a.after.id = id;
    a.hasAfter = true;
    if (updateById(head, id, c)) {
        if (!stackPush(riwayat, a)) std::cout << "Peringatan: riwayat penuh, aksi tidak dicatat.\n";
        std::cout << "Record diperbarui. Status: " << statusToString(c.status) << "\n";
    } else std::cout << "Gagal update.\n";
}

static void menuDelete(Node*& head) {
    std::string id = readLine("ID yang akan dihapus: ");
    if (inputSelesai) return;
    Candidate deleted;
    if (deleteById(head, id, &deleted)) {
        Action a;
        a.type = ActionType::DELETE_REC;
        a.before = deleted;
        a.hasBefore = true;
        if (!stackPush(riwayat, a)) std::cout << "Peringatan: riwayat penuh, aksi tidak dicatat.\n";
        std::cout << "Terhapus: " << deleted.id << " - " << deleted.judul << ". Sisa node: " << countNodes(head) << "\n";
    } else {
        std::cout << "ID tidak ditemukan.\n";
    }
}

static void menuSearch(Node* head) {
    std::cout << "Cari berdasarkan:\n1. ID (Linear Search)\n2. Kategori (Linear Search)\n3. Judul (Linear Search)\n";
    int mode = readInt("Pilih: ");
    if (inputSelesai) return;
    if (mode == 1) {
        std::string id = readLine("Masukkan ID: ");
        if (inputSelesai) return;
        Node* n = linearSearchById(head, id);
        if (n) { std::cout << "Ditemukan (pointer node): " << static_cast<const void*>(n) << "\n"; printNode(n); }
        else std::cout << "ID tidak ditemukan.\n";
    } else if (mode == 2) {
        std::string kategori = readLine("Masukkan kategori: ");
        if (inputSelesai) return;
        std::vector<Node*> hasil = linearSearchByKategori(head, kategori);
        std::cout << "Ditemukan: " << hasil.size() << " record.\n";
        for (Node* n : hasil) printNode(n);
    } else if (mode == 3) {
        std::string keyword = readLine("Masukkan kata kunci judul: ");
        if (inputSelesai) return;
        std::vector<Node*> hasil = linearSearchByJudul(head, keyword);
        std::cout << "Ditemukan: " << hasil.size() << " record.\n";
        for (Node* n : hasil) printNode(n);
    } else {
        std::cout << "Pilihan tidak dikenal.\n";
    }
}

static void menuRanking(Node* head) {
    showRanking(head);
}

static void menuSkorKomponen(Node* head) {
    showSkorKomponen(head, 30);
}

static void menuExcluded(Node* head) {
    showExcluded(head);
}

static void menuRiwayat(Node*& head) {
    std::cout << "\n=== Riwayat / Undo (Stack LIFO manual) ===\n"
              << "Jumlah aksi: " << stackSize(riwayat) << " / " << UndoStack::MAX << "\n";
    Action top;
    if (stackPeek(riwayat, top)) std::cout << "Aksi teratas: " << actionToString(top) << "\n";
    else std::cout << "Aksi teratas: (kosong)\n";
    std::cout << "1. Lihat seluruh riwayat (atas ke bawah)\n"
              << "2. Undo aksi terakhir\n"
              << "3. Bersihkan riwayat\n";
    int pilih = readInt("Pilih: ");
    if (inputSelesai) return;
    if (pilih == 1) {
        if (stackIsEmpty(riwayat)) { std::cout << "(Riwayat kosong)\n"; return; }
        for (int i = stackSize(riwayat) - 1; i >= 0; --i) {
            std::cout << (stackSize(riwayat) - i) << ". " << actionToString(riwayat.items[i]) << "\n";
        }
    } else if (pilih == 2) {
        std::string msg;
        bool ok = undoLastAction(head, riwayat, msg);
        std::cout << msg << "\n";
        if (ok) std::cout << "Total node sekarang: " << countNodes(head) << "\n";
    } else if (pilih == 3) {
        stackClear(riwayat);
        std::cout << "Riwayat dibersihkan.\n";
    } else {
        std::cout << "Pilihan tidak dikenal.\n";
    }
}

static void menuSave(Node* head) {
    std::string path = readLine("Path simpan CSV [default data/output_k09.csv]: ");
    if (inputSelesai) return;
    if (path.empty()) path = "data/output_k09.csv";
    std::string err;
    if (saveCsv(path, head, err)) std::cout << "Tersimpan ke " << path << " (total " << countNodes(head) << " record).\n";
    else std::cout << "Gagal simpan: " << err << "\n";
}

static void showMenu() {
    std::cout << "\n=== K09 Pengelolaan Koleksi Perpustakaan ===\n"
              << "1. Muat CSV (linked list)\n"
              << "2. Tampilkan semua (traverse)\n"
              << "3. Tambah record (insert)\n"
              << "4. Ubah record (update)\n"
              << "5. Hapus record (delete)\n"
              << "6. Cari (ID/kategori/judul, linear search)\n"
              << "7. Simpan CSV\n"
              << "8. Hitung jumlah node\n"
              << "9. Hitung skor & ranking (call stack + selection sort)\n"
              << "10. Tampil skor komponen (VALID)\n"
              << "11. Tampil alasan tidak masuk ranking\n"
              << "12. Riwayat / undo (stack LIFO manual)\n"
              << "0. Keluar\n";
}

int main() {
    Node* head = nullptr; // pointer head linked list manual
    stackInit(riwayat);
    bool running = true;
    while (running) {
        showMenu();
        int pilih = readInt("Pilih: ");
        if (inputSelesai) break;
        switch (pilih) {
            case 1: menuLoad(head); break;
            case 2: displayList(head); break;
            case 3: menuAdd(head); break;
            case 4: menuUpdate(head); break;
            case 5: menuDelete(head); break;
            case 6: menuSearch(head); break;
            case 7: menuSave(head); break;
            case 8: std::cout << "Jumlah node: " << countNodes(head) << "\n"; break;
            case 9: menuRanking(head); break;
            case 10: menuSkorKomponen(head); break;
            case 11: menuExcluded(head); break;
            case 12: menuRiwayat(head); break;
            case 0: running = false; break;
            default: std::cout << "Pilihan tidak dikenal.\n"; break;
        }
    }
    clearList(head); // cegah memory leak
    std::cout << "Selesai. List dibersihkan.\n";
    return 0;
}
