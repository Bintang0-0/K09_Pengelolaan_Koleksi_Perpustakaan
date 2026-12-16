#include "../src/algorithms.h"
#include "../src/linked_list.h"
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)
static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

static Candidate makeC(const std::string& id, const std::string& kategori, int tahun, int eks,
                       int kondisi, int freq, double tren, int butuh, Status st = Status::VALID,
                       const std::string& alasan = "") {
    Candidate c;
    c.id = id; c.judul = "Judul " + id; c.kategori = kategori;
    c.tahunTerbit = tahun; c.eksemplar = eks; c.kondisiFisik = kondisi;
    c.frekuensiPinjam = freq; c.trenPermintaan = tren; c.tingkatKebutuhan = butuh;
    c.status = st; c.alasanStatus = alasan; c.dataOrigin = "SYNTHETIC"; c.seed = 42;
    return c;
}

int main() {
    std::cout << "=== Test Integrasi K09 (M1/M2/S + menu data) ===\n";

    {
        Node* head = nullptr;
        LoadReport rep = loadCsv("data/dataset_synthetic.csv", head, true);
        T("e2e load 30", rep.totalRows == 30 && rep.loaded == 30 && countNodes(head) == 30);

        ScoreContext ctx = buildScoreContext(head);
        T("e2e konteks VALID 30", ctx.validCount == 30);
        T("e2e hitung skor 30", hitungSemuaSkor(head) == 30);

        std::vector<Candidate> r = buildRanking(head);
        T("e2e ranking 30", r.size() == 30);
        bool sorted = true;
        for (size_t i = 0; i + 1 < r.size(); ++i) {
            if (!rankingLebihBaik(r[i], r[i + 1]) && r[i].s == r[i + 1].s && r[i].m1 == r[i + 1].m1 && r[i].id > r[i + 1].id) sorted = false;
            if (r[i].s < r[i + 1].s) sorted = false;
        }
        T("e2e urutan S menurun", sorted);

        bool formulaOk = true, agregatOk = true, rentangOk = true;
        for (const Candidate& c : r) {
            if (!near(c.s, 0.50 * c.m1 + 0.50 * c.m2)) formulaOk = false;
            if (!near(c.m1, hitungM1(c, ctx)) || !near(c.m2, hitungM2(c, ctx))) agregatOk = false;
            double vals[] = {c.skorKategori, c.skorKebaruan, c.skorKelangkaan, c.skorKondisi,
                             c.skorFrekuensi, c.skorTren, c.skorKebutuhan, c.m1, c.m2, c.s};
            for (double v : vals) if (v < -1e-9 || v > 100.0 + 1e-9) rentangOk = false;
        }
        T("e2e S=0.50*M1+0.50*M2 untuk semua", formulaOk);
        T("e2e agregat M1/M2 konsisten", agregatOk);
        T("e2e semua skor 0-100", rentangOk);

        std::ostringstream oss;
        std::streambuf* old = std::cout.rdbuf(oss.rdbuf());
        showSkorKomponen(head, 3);
        showExcluded(head);
        std::cout.rdbuf(old);
        std::string out = oss.str();
        T("tampil komponen memuat header", out.find("Kategori") != std::string::npos && out.find("M1") != std::string::npos);
        T("tampil komponen memuat record", out.find("K09-") != std::string::npos);
        T("tampil alasan non-VALID", out.find("tidak ada record non-VALID") != std::string::npos);
        clearList(head);
    }

    {
        Node* head = nullptr;
        showSkorKomponen(head, 30);
        showExcluded(head);
        T("list kosong: komponen aman", countNodes(head) == 0);
        T("list kosong: exclude aman", buildRanking(head).empty());
    }

    {
        Node* head = nullptr;
        Candidate v = makeC("V1", "Referensi", 2020, 1, 4, 20, 30.0, 4);
        Candidate inc = makeC("I1", "Fiksi", 2020, 2, 2, 10, 1.0, 2, Status::DATA_INCOMPLETE, "judul kosong");
        Candidate inv = makeC("X1", "Komik", 2020, 2, 2, 10, 1.0, 2, Status::INVALID, "kategori tidak dikenal");
        insertBack(head, v); insertBack(head, inc); insertBack(head, inv);
        T("non-VALID difilter dari ranking", buildRanking(head).size() == 1);
        T("alasan incomplete tersimpan", inc.alasanStatus == "judul kosong");
        T("alasan invalid tersimpan", inv.alasanStatus == "kategori tidak dikenal");
        T("skor non-VALID nol", near(inc.s, 0.0) && near(inv.s, 0.0));

        head->data.status = Status::INVALID;
        head->data.alasanStatus = "diubah jadi invalid";
        hitungSemuaSkor(head);
        T("skor lama dihapus saat status berubah", near(head->data.m1, 0.0) && near(head->data.m2, 0.0) && near(head->data.s, 0.0));
        T("ranking kosong setelah semua non-VALID", buildRanking(head).empty());
        clearList(head);
    }

    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
