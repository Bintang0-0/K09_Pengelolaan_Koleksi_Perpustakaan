#include "../src/algorithms.h"
#include "../src/linked_list.h"
#include <cmath>
#include <iostream>
#include <string>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)
static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

static Candidate makeValid(const std::string& id, int freq, double tren, int kebutuhan) {
    Candidate c;
    c.id = id; c.judul = "Judul " + id; c.kategori = "Fiksi";
    c.tahunTerbit = 2020; c.eksemplar = 3; c.kondisiFisik = 2;
    c.frekuensiPinjam = freq; c.trenPermintaan = tren; c.tingkatKebutuhan = kebutuhan;
    c.status = Status::VALID; c.dataOrigin = "SYNTHETIC"; c.seed = 42;
    return c;
}

int main() {
    std::cout << "=== Test M2 K09 (Peminjaman) ===\n";

    // Frekuensi pinjam (BENEFIT)
    T("frekuensi min", near(scoreBenefit(0, 0, 20), 0.0));
    T("frekuensi tengah", near(scoreBenefit(10, 0, 20), 50.0));
    T("frekuensi max", near(scoreBenefit(20, 0, 20), 100.0));

    // Tren permintaan (BENEFIT, nilai negatif valid)
    T("tren min (negatif)", near(scoreBenefit(-10.0, -10.0, 30.0), 0.0));
    T("tren tengah", near(scoreBenefit(10.0, -10.0, 30.0), 50.0));
    T("tren max", near(scoreBenefit(30.0, -10.0, 30.0), 100.0));
    T("tren negatif di tengah rentang", near(scoreBenefit(-5.0, -10.0, 30.0), 12.5));

    // Tingkat kebutuhan (URGENCY ordinal 0-4)
    T("kebutuhan level 0", near(scoreLevel(0), 0.0));
    T("kebutuhan level 2 tengah", near(scoreLevel(2), 50.0));
    T("kebutuhan level 4 max", near(scoreLevel(4), 100.0));

    // max==min (pembagian nol dihindari)
    T("frekuensi max==min => 50", near(scoreBenefit(5, 5, 5), 50.0));
    T("tren max==min => 50", near(scoreBenefit(-3.0, -3.0, -3.0), 50.0));

    // Contoh hitung manual M2
    // Konteks: minFreq=0 maxFreq=20, minTren=-10 maxTren=30
    {
        Node* head = nullptr;
        insertBack(head, makeValid("X", 20, 30.0, 4));   // best
        insertBack(head, makeValid("Y", 0, -10.0, 0));   // worst
        insertBack(head, makeValid("Z", 10, 10.0, 2));   // middle
        insertBack(head, makeValid("N", 5, -5.0, 1));    // negatif valid
        ScoreContext ctx = buildScoreContext(head);
        T("ctx minFreq", ctx.minFrekuensi == 0);
        T("ctx maxFreq", ctx.maxFrekuensi == 20);
        T("ctx minTren", near(ctx.minTren, -10.0));
        T("ctx maxTren", near(ctx.maxTren, 30.0));

        hitungS(head->data, ctx); // X
        hitungS(head->next->data, ctx); // Y
        hitungS(head->next->next->data, ctx); // Z
        hitungS(head->next->next->next->data, ctx); // N

        const Candidate& x = head->data;
        T("X skorFrekuensi=100", near(x.skorFrekuensi, 100.0));
        T("X skorTren=100", near(x.skorTren, 100.0));
        T("X skorKebutuhan=100", near(x.skorKebutuhan, 100.0));
        T("X M2=100", near(x.m2, 100.0));

        const Candidate& y = head->next->data;
        T("Y skorFrekuensi=0", near(y.skorFrekuensi, 0.0));
        T("Y skorTren=0", near(y.skorTren, 0.0));
        T("Y skorKebutuhan=0", near(y.skorKebutuhan, 0.0));
        T("Y M2=0", near(y.m2, 0.0));

        const Candidate& z = head->next->next->data;
        T("Z skorFrekuensi=50", near(z.skorFrekuensi, 50.0));
        T("Z skorTren=50", near(z.skorTren, 50.0));
        T("Z skorKebutuhan=50", near(z.skorKebutuhan, 50.0));
        // M2 = 0.50*50 + 0.30*50 + 0.20*50 = 25 + 15 + 10 = 50
        T("Z M2=50", near(z.m2, 50.0));

        const Candidate& n = head->next->next->next->data;
        T("N skorFrekuensi=25", near(n.skorFrekuensi, 25.0));
        T("N skorTren=12.5 (negatif valid)", near(n.skorTren, 12.5));
        T("N skorKebutuhan=25", near(n.skorKebutuhan, 25.0));
        // M2 = 0.50*25 + 0.30*12.5 + 0.20*25 = 12.5 + 3.75 + 5 = 21.25
        T("N M2=21.25", near(n.m2, 21.25));
        clearList(head);
    }

    // Total bobot M2 = 100%
    T("bobot M2 total 100%", near(0.50 + 0.30 + 0.20, 1.0));

    // Data kosong/DATA_INCOMPLETE tidak dihitung
    {
        Node* head = nullptr;
        Candidate bad = makeValid("B1", 10, 5.0, 2);
        bad.status = Status::DATA_INCOMPLETE;
        bad.alasanStatus = "field kosong";
        insertBack(head, bad);
        ScoreContext ctx = buildScoreContext(head);
        T("DATA_INCOMPLETE tidak masuk konteks (validCount=0)", ctx.validCount == 0);
        int n = hitungSemuaSkor(head);
        T("DATA_INCOMPLETE tidak dihitung", n == 0);
        T("skor M2 tetap 0 (tidak dipakai ranking)", near(head->data.m2, 0.0));
        clearList(head);
    }

    // INVALID (rentang salah) tidak dihitung
    {
        Node* head = nullptr;
        Candidate bad = makeValid("B2", -1, 0.0, 2);
        bad.status = Status::INVALID;
        bad.alasanStatus = "frekuensi_pinjam negatif";
        insertBack(head, bad);
        int n = hitungSemuaSkor(head);
        T("INVALID tidak dihitung", n == 0);
        clearList(head);
    }

    // Rentang nol pada dataset (semua frekuensi sama, semua tren sama)
    {
        Node* head = nullptr;
        insertBack(head, makeValid("R1", 7, 2.0, 1));
        insertBack(head, makeValid("R2", 7, 2.0, 3));
        ScoreContext ctx = buildScoreContext(head);
        T("ctx frekuensi max==min", ctx.minFrekuensi == ctx.maxFrekuensi);
        T("ctx tren max==min", near(ctx.minTren, ctx.maxTren));
        hitungSemuaSkor(head);
        T("rentang nol frekuensi => 50 R1", near(head->data.skorFrekuensi, 50.0));
        T("rentang nol frekuensi => 50 R2", near(head->next->data.skorFrekuensi, 50.0));
        T("rentang nol tren => 50 R1", near(head->data.skorTren, 50.0));
        T("rentang nol tren => 50 R2", near(head->next->data.skorTren, 50.0));
        // kebutuhan tetap ordinal: R1 level 1 = 25, R2 level 3 = 75
        T("kebutuhan ordinal tetap dihitung R1=25", near(head->data.skorKebutuhan, 25.0));
        T("M2 R1 = 0.50*50 + 0.30*50 + 0.20*25 = 45", near(head->data.m2, 45.0));
        clearList(head);
    }

    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
