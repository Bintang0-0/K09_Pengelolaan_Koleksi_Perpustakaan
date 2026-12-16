#include "../src/algorithms.h"
#include "../src/linked_list.h"
#include <cmath>
#include <iostream>
#include <string>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)
static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

static Candidate makeValid(const std::string& id, const std::string& kategori, int tahun, int eks, int kondisi) {
    Candidate c;
    c.id = id; c.judul = "Judul " + id; c.kategori = kategori;
    c.tahunTerbit = tahun; c.eksemplar = eks; c.kondisiFisik = kondisi;
    c.frekuensiPinjam = 10; c.trenPermintaan = 0.0; c.tingkatKebutuhan = 2;
    c.status = Status::VALID; c.dataOrigin = "SYNTHETIC"; c.seed = 42;
    return c;
}

int main() {
    std::cout << "=== Test M1 K09 (Koleksi) ===\n";

    // Konversi indikator terpisah: min/maks/tengah
    T("kebaruan BENEFIT min", near(scoreBenefit(2000, 2000, 2020), 0.0));
    T("kebaruan BENEFIT tengah", near(scoreBenefit(2010, 2000, 2020), 50.0));
    T("kebaruan BENEFIT max", near(scoreBenefit(2020, 2000, 2020), 100.0));

    T("kelangkaan COST min(eksemplar sedikit=prioritas tinggi)", near(scoreCost(1, 1, 11), 100.0));
    T("kelangkaan COST tengah", near(scoreCost(6, 1, 11), 50.0));
    T("kelangkaan COST max(eksemplar banyak=prioritas rendah)", near(scoreCost(11, 1, 11), 0.0));

    T("kondisi fisik level 0", near(scoreLevel(0), 0.0));
    T("kondisi fisik level 2 tengah", near(scoreLevel(2), 50.0));
    T("kondisi fisik level 4 max", near(scoreLevel(4), 100.0));

    // Batas kategori (mapping eksplisit K09)
    T("kategori Buku teks=80", near(scoreKategori("Buku teks"), 80.0));
    T("kategori Referensi=100", near(scoreKategori("Referensi"), 100.0));
    T("kategori Fiksi=40", near(scoreKategori("Fiksi"), 40.0));
    T("kategori Majalah=30", near(scoreKategori("Majalah"), 30.0));
    T("kategori Lainnya=20", near(scoreKategori("Lainnya"), 20.0));
    T("kategori tak dikenal=0 (bukan default diam-diam, dicegah validasi)", near(scoreKategori("Komik"), 0.0));

    // Rentang nol max==min => 50
    T("BENEFIT max==min => 50", near(scoreBenefit(2015, 2015, 2015), 50.0));
    T("COST max==min => 50", near(scoreCost(3, 3, 3), 50.0));

    // Contoh hitung manual M1
    // Dataset konteks: tahun min=2000 max=2020, eksemplar min=1 max=11
    // Record: Referensi, tahun 2020, eksemplar 1, kondisi 4
    // kategori=100, kebaruan=100*(2020-2000)/(2020-2000)=100, kelangkaan=100*(11-1)/(11-1)=100, kondisi=100
    // M1 = 0.50*100 + 0.20*100 + 0.15*100 + 0.15*100 = 100
    {
        Node* head = nullptr;
        insertBack(head, makeValid("T1", "Referensi", 2020, 1, 4)); // best
        insertBack(head, makeValid("T2", "Majalah", 2000, 11, 0));   // worst
        insertBack(head, makeValid("T3", "Buku teks", 2010, 6, 2));  // middle
        ScoreContext ctx = buildScoreContext(head);
        hitungS(head->data, ctx); // T1
        hitungS(head->next->data, ctx); // T2
        hitungS(head->next->next->data, ctx); // T3

        const Candidate& t1 = head->data;
        T("manual T1 skorKategori=100", near(t1.skorKategori, 100.0));
        T("manual T1 skorKebaruan=100", near(t1.skorKebaruan, 100.0));
        T("manual T1 skorKelangkaan=100", near(t1.skorKelangkaan, 100.0));
        T("manual T1 skorKondisi=100", near(t1.skorKondisi, 100.0));
        T("manual T1 M1=100", near(t1.m1, 100.0));

        const Candidate& t2 = head->next->data;
        T("manual T2 skorKategori=30", near(t2.skorKategori, 30.0));
        T("manual T2 skorKebaruan=0", near(t2.skorKebaruan, 0.0));
        T("manual T2 skorKelangkaan=0", near(t2.skorKelangkaan, 0.0));
        T("manual T2 skorKondisi=0", near(t2.skorKondisi, 0.0));
        // M1 = 0.50*30 + 0.20*0 + 0.15*0 + 0.15*0 = 15
        T("manual T2 M1=15", near(t2.m1, 15.0));

        const Candidate& t3 = head->next->next->data;
        T("manual T3 skorKategori=80", near(t3.skorKategori, 80.0));
        T("manual T3 skorKebaruan=50", near(t3.skorKebaruan, 50.0));
        T("manual T3 skorKelangkaan=50", near(t3.skorKelangkaan, 50.0));
        T("manual T3 skorKondisi=50", near(t3.skorKondisi, 50.0));
        // M1 = 0.50*80 + 0.20*50 + 0.15*50 + 0.15*50 = 40 + 10 + 7.5 + 7.5 = 65
        T("manual T3 M1=65", near(t3.m1, 65.0));
        clearList(head);
    }

    // Total bobot M1 = 100%
    T("bobot M1 total 100%", near(0.50 + 0.20 + 0.15 + 0.15, 1.0));

    // Data kosong/DATA_INCOMPLETE tidak dihitung dalam konteks
    {
        Node* head = nullptr;
        Candidate bad = makeValid("B1", "Fiksi", 2020, 2, 2);
        bad.status = Status::DATA_INCOMPLETE;
        bad.alasanStatus = "judul kosong";
        insertBack(head, bad);
        ScoreContext ctx = buildScoreContext(head);
        T("DATA_INCOMPLETE tidak masuk konteks (validCount=0)", ctx.validCount == 0);
        int n = hitungSemuaSkor(head);
        T("DATA_INCOMPLETE tidak dihitung", n == 0);
        T("skor M1 tetap 0 (tidak dipakai ranking)", near(head->data.m1, 0.0));
        clearList(head);
    }

    // Kategori tak dikenal => INVALID oleh validasi, tidak masuk ranking
    {
        Node* head = nullptr;
        Candidate bad = makeValid("B2", "Komik", 2020, 2, 2);
        bad.status = Status::INVALID;
        bad.alasanStatus = "kategori tidak dikenal";
        insertBack(head, bad);
        int n = hitungSemuaSkor(head);
        T("kategori tak dikenal INVALID tidak dihitung", n == 0);
        clearList(head);
    }

    // Rentang nol pada dataset nyata (semua tahun sama)
    {
        Node* head = nullptr;
        insertBack(head, makeValid("R1", "Fiksi", 2020, 1, 2));
        insertBack(head, makeValid("R2", "Fiksi", 2020, 5, 2));
        ScoreContext ctx = buildScoreContext(head);
        T("ctx tahun max==min terdeteksi", ctx.minTahun == ctx.maxTahun);
        hitungSemuaSkor(head);
        T("rentang nol tahun => skor kebaruan 50 untuk R1", near(head->data.skorKebaruan, 50.0));
        T("rentang nol tahun => skor kebaruan 50 untuk R2", near(head->next->data.skorKebaruan, 50.0));
        clearList(head);
    }

    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
