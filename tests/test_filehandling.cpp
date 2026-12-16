#include "../src/linked_list.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)

static const char* HDR = "id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed\n";

static Candidate makeC(const std::string& id, const std::string& judul, double tren) {
    Candidate c;
    c.id = id; c.judul = judul; c.kategori = "Referensi"; c.tahunTerbit = 2018;
    c.eksemplar = 4; c.kondisiFisik = 3; c.frekuensiPinjam = 12; c.trenPermintaan = tren;
    c.tingkatKebutuhan = 2; c.status = Status::VALID; c.alasanStatus = "";
    c.dataOrigin = "SYNTHETIC"; c.seed = 42;
    return c;
}

static void writeFile(const char* path, const std::string& content) {
    std::ofstream out(path, std::ios::trunc);
    out << content;
}

int main() {
    std::cout << "=== Test File Handling Transaksional K09 ===\n";

    Node* head = nullptr;
    insertBack(head, makeC("ACTIVE", "Data aktif", 1.0));

    LoadReport missing = loadCsv("/tmp/k09_tidak_ada.csv", head, true);
    T("file tidak ditemukan: 0 loaded", missing.loaded == 0);
    T("file tidak ditemukan: active utuh", countNodes(head) == 1 && findById(head, "ACTIVE") != nullptr);
    T("file tidak ditemukan: ada pesan", missing.messages.find("ERROR") != std::string::npos);

    writeFile("/tmp/k09_empty.csv", "");
    LoadReport empty = loadCsv("/tmp/k09_empty.csv", head, true);
    T("file kosong: 0 loaded", empty.loaded == 0);
    T("file kosong: active utuh", countNodes(head) == 1 && findById(head, "ACTIVE") != nullptr);

    writeFile("/tmp/k09_corrupt.csv", std::string(HDR) + "BARIS_RUSAK\ngugus,field\n");
    LoadReport corrupt = loadCsv("/tmp/k09_corrupt.csv", head, true);
    T("file rusak: 0 loaded", corrupt.loaded == 0);
    T("file rusak: active utuh", countNodes(head) == 1 && findById(head, "ACTIVE") != nullptr);
    T("file rusak: failed tercatat", corrupt.failed >= 2);

    writeFile("/tmp/k09_dup.csv", std::string(HDR) +
        "K09-100,Judul Satu,Referensi,2019,1,2,3,1.5,1,VALID,SYNTHETIC,42\n" +
        "K09-100,Judul Dua,Referensi,2020,1,2,3,1.5,1,VALID,SYNTHETIC,42\n");
    Node* dupHead = nullptr;
    LoadReport dup = loadCsv("/tmp/k09_dup.csv", dupHead, true);
    T("duplikat: 1 loaded", dup.loaded == 1);
    T("duplikat: 1 failed", dup.failed == 1);
    T("duplikat: count 1", countNodes(dupHead) == 1);
    T("duplikat: judul pertama dipertahankan", dupHead && dupHead->data.judul == "Judul Satu");

    writeFile("/tmp/k09_missingfield.csv", std::string(HDR) +
        "K09-200,,Referensi,2019,1,2,3,1.5,1,VALID,SYNTHETIC,42\n");
    Node* incHead = nullptr;
    LoadReport inc = loadCsv("/tmp/k09_missingfield.csv", incHead, true);
    T("field kurang: diparse sebagai record", inc.loaded == 1 && countNodes(incHead) == 1);
    T("field kurang: status DATA_INCOMPLETE", incHead && incHead->data.status == Status::DATA_INCOMPLETE);

    Node* roundHead = nullptr;
    Candidate a = makeC("K09-301", "Judul, dengan koma", 1.23456789012345);
    Candidate b = makeC("K09-302", "Judul \"dengan tanda kutip\"", -3.14159265358979);
    insertBack(roundHead, a);
    insertBack(roundHead, b);
    std::string err;
    T("save round-trip: sukses", saveCsv("/tmp/k09_roundtrip.csv", roundHead, err));
    Node* reload = nullptr;
    LoadReport rr = loadCsv("/tmp/k09_roundtrip.csv", reload, true);
    T("round-trip: 2 loaded", rr.loaded == 2 && rr.failed == 0);
    T("round-trip: reversed", reload && reload->next != nullptr &&
      reload->data.id == "K09-301" && reload->next->data.id == "K09-302");
    T("round-trip: koma utuh", reload && reload->data.judul == a.judul);
    T("round-trip: kutip utuh", reload && reload->next && reload->next->data.judul == b.judul);
    T("round-trip: presisi tren A", reload && std::fabs(reload->data.trenPermintaan - a.trenPermintaan) < 1e-12);
    T("round-trip: presisi tren B", reload && reload->next && std::fabs(reload->next->data.trenPermintaan - b.trenPermintaan) < 1e-12);
    T("round-trip: semua field sama", reload && reload->next && sameCandidate(a, reload->data) && sameCandidate(b, reload->next->data));

    writeFile("/tmp/k09_append.csv", std::string(HDR) +
        "K09-100,Judul Satu,Referensi,2019,1,2,3,1.5,1,VALID,SYNTHETIC,42\n" +
        "K09-101,Judul Baru,Referensi,2019,1,2,3,1.5,1,VALID,SYNTHETIC,42\n");
    LoadReport ap = loadCsv("/tmp/k09_append.csv", dupHead, false);
    T("append transaksional: 1 ditambah", ap.loaded == 1 && ap.failed == 1);
    T("append transaksional: count 2", countNodes(dupHead) == 2 && findById(dupHead, "K09-101") != nullptr);

    Candidate bad = makeC("K09-400", "Baris\nbaru", 1.0);
    Node* badHead = nullptr;
    insertBack(badHead, bad);
    err.clear();
    T("save newline: ditolak", !saveCsv("/tmp/k09_newline.csv", badHead, err));
    T("save newline: pesan error", !err.empty());

    err.clear();
    T("save path invalid: ditolak", !saveCsv("/tmp/k09_folder_tidak_ada/out.csv", roundHead, err));
    T("save path invalid: pesan error", !err.empty());

    clearList(head);
    clearList(dupHead);
    clearList(incHead);
    clearList(roundHead);
    clearList(reload);
    clearList(badHead);
    std::remove("/tmp/k09_empty.csv");
    std::remove("/tmp/k09_corrupt.csv");
    std::remove("/tmp/k09_dup.csv");
    std::remove("/tmp/k09_missingfield.csv");
    std::remove("/tmp/k09_roundtrip.csv");
    std::remove("/tmp/k09_append.csv");
    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
