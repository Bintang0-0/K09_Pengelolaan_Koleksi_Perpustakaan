#include "../src/linked_list.h"
#include <iostream>
#include <cassert>
#include <cstdio>
#include <fstream>

static int passed=0, failed=0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)

static Candidate makeC(const std::string& id, const std::string& judul="Judul", const std::string& kat="Fiksi",
                       int tahun=2020,int eks=3,int kondisi=2,int freq=10,double tren=1.5,int butuh=2,
                       Status st=Status::VALID) {
    Candidate c; c.id=id; c.judul=judul; c.kategori=kat; c.tahunTerbit=tahun; c.eksemplar=eks;
    c.kondisiFisik=kondisi; c.frekuensiPinjam=freq; c.trenPermintaan=tren; c.tingkatKebutuhan=butuh;
    c.status=st; c.dataOrigin="SYNTHETIC"; c.seed=42; return c;
}

int main() {
    std::cout << "=== Test Linked List CRUD (K09) ===\n";
    Node* head = nullptr;
    // 1. list kosong
    T("empty: head null", head == nullptr);
    T("empty: count 0", countNodes(head) == 0);
    T("empty: find null", findById(head, "K09-001") == nullptr);
    Candidate delOut;
    T("empty: delete fail", deleteById(head, "K09-001", &delOut) == false);
    T("empty: update fail", updateById(head, "K09-001", makeC("K09-001")) == false);

    // 2. satu node
    insertBack(head, makeC("K09-001","Satu"));
    T("one: count 1", countNodes(head) == 1);
    T("one: find exists", findById(head, "K09-001") != nullptr);
    T("one: find missing", findById(head, "K09-999") == nullptr);

    // 3. banyak node
    insertBack(head, makeC("K09-002","Dua"));
    insertBack(head, makeC("K09-003","Tiga"));
    insertFront(head, makeC("K09-000","NolDepan"));
    T("many: count 4", countNodes(head) == 4);
    T("many: head is front insert", head != nullptr && head->data.id == "K09-000");
    T("many: find middle", findById(head, "K09-002") != nullptr);
    T("many: idExists duplicate check", idExists(head, "K09-003") == true);

    // 4. duplicate ID ditolak oleh caller (idExists)
    T("duplicate: idExists true", idExists(head, "K09-001") == true);

    // 5. update
    Candidate upd = makeC("K09-002","Dua-Updated","Referensi",2022,1,4,50,10.0,3);
    T("update: existing", updateById(head, "K09-002", upd) == true);
    Node* n2 = findById(head, "K09-002");
    T("update: value changed", n2 && n2->data.judul == "Dua-Updated" && n2->data.kategori == "Referensi");
    T("update: missing", updateById(head, "K09-999", upd) == false);

    // 6. delete posisi tengah
    Candidate deleted;
    T("delete middle: ok", deleteById(head, "K09-001", &deleted) == true);
    T("delete middle: returned correct", deleted.id == "K09-001");
    T("delete middle: gone", findById(head, "K09-001") == nullptr);
    T("delete middle: count 3", countNodes(head) == 3);

    // 7. delete head
    T("delete head: ok", deleteById(head, "K09-000", &deleted) == true);
    T("delete head: new head is K09-002", head && head->data.id == "K09-002");
    T("delete head: count 2", countNodes(head) == 2);

    // 8. delete tail
    T("delete tail: ok", deleteById(head, "K09-003", &deleted) == true);
    T("delete tail: count 1", countNodes(head) == 1);
    T("delete tail: remaining is K09-002", head && head->data.id == "K09-002" && head->next == nullptr);

    // 9. delete not found
    T("delete missing: fail", deleteById(head, "K09-999", &deleted) == false);

    // 10. delete last node -> empty
    T("delete last: ok", deleteById(head, "K09-002", &deleted) == true);
    T("after delete all: head null", head == nullptr);
    T("after delete all: count 0", countNodes(head) == 0);

    // 11. load CSV 30
    Node* dataHead = nullptr;
    LoadReport rep = loadCsv("data/dataset_synthetic.csv", dataHead, true);
    std::cout << "Load report: total=" << rep.totalRows << " loaded=" << rep.loaded << " failed=" << rep.failed << "\n";
    if (!rep.messages.empty()) std::cout << rep.messages;
    T("load csv: 30 rows", rep.totalRows == 30);
    T("load csv: 30 loaded", rep.loaded == 30);
    T("load csv: 0 failed", rep.failed == 0);
    T("load csv: count 30", countNodes(dataHead) == 30);
    T("load csv: find K09-001", findById(dataHead, "K09-001") != nullptr);
    T("load csv: find K09-030", findById(dataHead, "K09-030") != nullptr);
    T("load csv: missing", findById(dataHead, "K09-999") == nullptr);

    // 12. duplicate in CSV load (simulate by loading again without clear into existing)
    LoadReport rep2 = loadCsv("data/dataset_synthetic.csv", dataHead, false);
    std::cout << "Reload-no-clear report: total=" << rep2.totalRows << " loaded=" << rep2.loaded << " failed=" << rep2.failed << "\n";
    T("reload dup: 0 loaded", rep2.loaded == 0);
    T("reload dup: 30 failed as dup", rep2.failed == 30);
    T("reload dup: count still 30", countNodes(dataHead) == 30);

    // 13. bad line parse
    const char* badPath = "/tmp/k09_bad.csv";
    {
        std::ofstream out(badPath);
        out << "id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed\n";
        out << "K09-900,Judul Bagus,Fiksi,2020,2,3,10,1.5,2,VALID,SYNTHETIC,42\n";
        out << "BROKEN_LINE_ONLY_TWO,fields\n"; // bad
        out << "K09-901,Judul2,Referensi,2019,1,2,5,-1.0,1,VALID,SYNTHETIC,42\n";
    }
    Node* badHead = nullptr;
    LoadReport rep3 = loadCsv(badPath, badHead, true);
    std::cout << "Bad-CSV report: total=" << rep3.totalRows << " loaded=" << rep3.loaded << " failed=" << rep3.failed << "\n";
    if (!rep3.messages.empty()) std::cout << rep3.messages;
    T("bad csv: total rows 3", rep3.totalRows == 3);
    T("bad csv: loaded 2 (good ones)", rep3.loaded == 2);
    T("bad csv: failed 1 (bad line)", rep3.failed == 1);
    T("bad csv: count 2", countNodes(badHead) == 2);
    T("bad csv: has K09-900", findById(badHead, "K09-900") != nullptr);
    T("bad csv: has K09-901", findById(badHead, "K09-901") != nullptr);

    // 14. save and reload
    std::string err;
    bool saved = saveCsv("/tmp/k09_saved.csv", dataHead, err);
    T("save: ok", saved);
    Node* reloadHead = nullptr;
    LoadReport rep4 = loadCsv("/tmp/k09_saved.csv", reloadHead, true);
    T("reload saved: 30 loaded", rep4.loaded == 30);
    T("reload saved: count 30", countNodes(reloadHead) == 30);

    // cleanup
    clearList(dataHead);
    clearList(badHead);
    clearList(reloadHead);
    T("clear: dataHead null", dataHead == nullptr);
    T("clear: badHead null", badHead == nullptr);

    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
