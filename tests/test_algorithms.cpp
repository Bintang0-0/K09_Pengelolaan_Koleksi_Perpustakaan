#include "../src/algorithms.h"
#include "../src/linked_list.h"
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

static Candidate makeC(const std::string& id, double s, double m1, const std::string& kategori = "Fiksi",
                       Status st = Status::VALID) {
    Candidate c;
    c.id = id; c.judul = "Judul " + id; c.kategori = kategori;
    c.tahunTerbit = 2020; c.eksemplar = 3; c.kondisiFisik = 2;
    c.frekuensiPinjam = 10; c.trenPermintaan = 1.0; c.tingkatKebutuhan = 2;
    c.status = st; c.s = s; c.m1 = m1; c.m2 = 0.0;
    return c;
}

int main() {
    std::cout << "=== Test Sorting, Searching, Call Stack (K09) ===\n";

    T("benefit min", near(scoreBenefit(10, 10, 20), 0.0));
    T("benefit mid", near(scoreBenefit(15, 10, 20), 50.0));
    T("benefit max", near(scoreBenefit(20, 10, 20), 100.0));
    T("cost min-value gets 100", near(scoreCost(10, 10, 20), 100.0));
    T("cost max-value gets 0", near(scoreCost(20, 10, 20), 0.0));
    T("benefit zero range = 50", near(scoreBenefit(7, 7, 7), 50.0));
    T("cost zero range = 50", near(scoreCost(7, 7, 7), 50.0));
    T("level 0", near(scoreLevel(0), 0.0));
    T("level 4", near(scoreLevel(4), 100.0));
    T("kategori referensi", near(scoreKategori("Referensi"), 100.0));
    T("kategori tidak dikenal = 0", near(scoreKategori("Misterius"), 0.0));

    {
        std::vector<Candidate> data;
        selectionSortRanking(data);
        T("sort empty", data.empty());
    }
    {
        std::vector<Candidate> data;
        data.push_back(makeC("K09-001", 70.0, 60.0));
        selectionSortRanking(data);
        T("sort one element", data.size() == 1 && data[0].id == "K09-001");
    }
    {
        std::vector<Candidate> data;
        data.push_back(makeC("C", 10.0, 5.0));
        data.push_back(makeC("B", 50.0, 40.0));
        data.push_back(makeC("A", 90.0, 80.0));
        selectionSortRanking(data);
        T("sort reversed input", data[0].id == "A" && data[1].id == "B" && data[2].id == "C");
    }
    {
        std::vector<Candidate> data;
        data.push_back(makeC("K09-003", 75.0, 60.0));
        data.push_back(makeC("K09-001", 75.0, 80.0));
        data.push_back(makeC("K09-002", 75.0, 60.0));
        selectionSortRanking(data);
        T("tie: M1 descending", data[0].id == "K09-001");
        T("tie: ID ascending", data[1].id == "K09-002" && data[2].id == "K09-003");
    }
    {
        Node* head = nullptr;
        T("ranking empty list", buildRanking(head).empty());
        insertBack(head, makeC("V1", 0.0, 0.0, "Fiksi", Status::VALID));
        insertBack(head, makeC("I1", 0.0, 0.0, "Fiksi", Status::DATA_INCOMPLETE));
        insertBack(head, makeC("X1", 0.0, 0.0, "Fiksi", Status::INVALID));
        std::vector<Candidate> r = buildRanking(head);
        T("ranking filters non-VALID", r.size() == 1 && r[0].id == "V1");
        clearList(head);
    }
    {
        Node* head = nullptr;
        Candidate a = makeC("A", 0.0, 0.0, "Referensi"); a.judul = "Panduan C++";
        Candidate b = makeC("B", 0.0, 0.0, "Fiksi"); b.judul = "Hutan Hujan";
        insertBack(head, a); insertBack(head, b);
        T("linear search id found", linearSearchById(head, "B") != nullptr);
        T("linear search id missing", linearSearchById(head, "Z") == nullptr);
        T("linear search kategori found", linearSearchByKategori(head, "Referensi").size() == 1);
        T("linear search kategori missing", linearSearchByKategori(head, "Majalah").empty());
        T("linear search judul ignore case", linearSearchByJudul(head, "c++").size() == 1);
        T("linear search judul missing", linearSearchByJudul(head, "xyz").empty());
        T("rankingLebihBaik S desc", rankingLebihBaik(makeC("A", 90.0, 1.0), makeC("B", 80.0, 100.0)));
        clearList(head);
    }
    {
        Node* head = nullptr;
        Candidate c = makeC("K09-001", 0.0, 0.0, "Referensi");
        c.tahunTerbit = 2020; c.eksemplar = 2; c.kondisiFisik = 3;
        c.frekuensiPinjam = 8; c.trenPermintaan = -2.0; c.tingkatKebutuhan = 1;
        insertBack(head, c);
        ScoreContext ctx = buildScoreContext(head);
        T("ctx one valid", ctx.validCount == 1);
        T("ctx zero range", ctx.minTahun == ctx.maxTahun && ctx.minEksemplar == ctx.maxEksemplar);
        int n = hitungSemuaSkor(head);
        T("hitungSemuaSkor count", n == 1);
        T("call stack hitungS sets skor", near(head->data.s, 0.50 * head->data.m1 + 0.50 * head->data.m2));
        T("zero range indicator = 50", near(head->data.skorKebaruan, 50.0) && near(head->data.skorFrekuensi, 50.0));
        clearList(head);
    }
    {
        Node* head = nullptr;
        LoadReport rep = loadCsv("data/dataset_synthetic.csv", head, true);
        T("load 30 for ranking", rep.loaded == 30 && countNodes(head) == 30);
        std::vector<Candidate> r = buildRanking(head);
        T("ranking 30 valid sorted", r.size() == 30 && r[0].s >= r[1].s && r[28].s >= r[29].s);
        clearList(head);
    }

    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
