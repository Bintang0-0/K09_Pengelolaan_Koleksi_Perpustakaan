#include "../src/algorithms.h"
#include "../src/linked_list.h"
#include <cmath>
#include <iostream>
#include <set>
#include <string>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)
static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

int main() {
    std::cout << "=== Test Dataset Sintetis & Relasi K09 ===\n";
    Node* head = nullptr;
    LoadReport rep = loadCsv("data/dataset_synthetic.csv", head, true);
    T("dataset: 30 baris data", rep.totalRows == 30);
    T("dataset: 30 loaded", rep.loaded == 30);
    T("dataset: 0 gagal", rep.failed == 0);
    T("dataset: 30 node", countNodes(head) == 30);

    std::set<std::string> ids;
    std::set<std::string> judul;
    std::set<std::string> kategori;
    bool semuaValid = true, semuaSintetis = true, semuaSeed42 = true;
    bool rentangOk = true, semuaUrut = true;
    int indeks = 1;
    int negatifTren = 0;
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        ids.insert(c.id);
        judul.insert(c.judul);
        kategori.insert(c.kategori);
        if (c.status != Status::VALID) semuaValid = false;
        if (c.dataOrigin != "SYNTHETIC") semuaSintetis = false;
        if (c.seed != 42) semuaSeed42 = false;
        if (c.id != "K09-" + std::string(3 - std::to_string(indeks).size(), '0') + std::to_string(indeks)) semuaUrut = false;
        if (c.tahunTerbit < 1990 || c.tahunTerbit > 2026 ||
            c.eksemplar < 1 || c.eksemplar > 12 ||
            c.kondisiFisik < 0 || c.kondisiFisik > 4 ||
            c.frekuensiPinjam < 0 || c.frekuensiPinjam > 90 ||
            c.trenPermintaan < -35.0 || c.trenPermintaan > 45.0 ||
            c.tingkatKebutuhan < 0 || c.tingkatKebutuhan > 4) rentangOk = false;
        if (c.trenPermintaan < 0.0) negatifTren++;
        indeks++;
        cur = cur->next;
    }
    T("dataset: ID unik 30", ids.size() == 30);
    T("dataset: ID K09-001..K09-030 berurutan", semuaUrut && indeks == 31);
    T("dataset: judul unik 30", judul.size() == 30);
    T("dataset: semua status VALID", semuaValid);
    T("dataset: semua SYNTHETIC", semuaSintetis);
    T("dataset: semua seed 42", semuaSeed42);
    T("dataset: semua nilai dalam rentang", rentangOk);
    T("dataset: kelima kategori hadir", kategori.size() == 5 &&
      kategori.count("Buku teks") == 1 && kategori.count("Referensi") == 1 &&
      kategori.count("Fiksi") == 1 && kategori.count("Majalah") == 1 &&
      kategori.count("Lainnya") == 1);
    T("dataset: ada tren negatif valid", negatifTren > 0);

    Node* lo = findById(head, "K09-001");
    Node* hi = findById(head, "K09-002");
    T("boundary bawah: field deterministik", lo && lo->data.kategori == "Majalah" &&
      lo->data.tahunTerbit == 1990 && lo->data.eksemplar == 1 && lo->data.kondisiFisik == 0 &&
      lo->data.frekuensiPinjam == 0 && near(lo->data.trenPermintaan, -20.0) && lo->data.tingkatKebutuhan == 0);
    T("boundary atas: field deterministik", hi && hi->data.kategori == "Referensi" &&
      hi->data.tahunTerbit == 2026 && hi->data.eksemplar == 12 && hi->data.kondisiFisik == 4 &&
      hi->data.frekuensiPinjam == 90 && near(hi->data.trenPermintaan, 40.0) && hi->data.tingkatKebutuhan == 4);

    ScoreContext ctx = buildScoreContext(head);
    T("konteks: 30 VALID", ctx.validCount == 30);
    T("konteks: min/max sesuai boundary", ctx.minTahun == 1990 && ctx.maxTahun == 2026 &&
      ctx.minEksemplar == 1 && ctx.maxEksemplar == 12 &&
      ctx.minFrekuensi == 0 && ctx.maxFrekuensi == 90 &&
      near(ctx.minTren, -20.0) && near(ctx.maxTren, 40.0));
    T("skor: dihitung 30", hitungSemuaSkor(head) == 30);

    bool formulaOk = true, rentangSkorOk = true;
    cur = head;
    while (cur != nullptr) {
        if (!near(cur->data.s, 0.50 * cur->data.m1 + 0.50 * cur->data.m2)) formulaOk = false;
        double vals[] = {cur->data.skorKategori, cur->data.skorKebaruan, cur->data.skorKelangkaan,
                         cur->data.skorKondisi, cur->data.skorFrekuensi, cur->data.skorTren,
                         cur->data.skorKebutuhan, cur->data.m1, cur->data.m2, cur->data.s};
        for (double v : vals) if (v < -1e-9 || v > 100.0 + 1e-9) rentangSkorOk = false;
        cur = cur->next;
    }
    T("skor: S=0.50*M1+0.50*M2 semua record", formulaOk);
    T("skor: semua indikator 0-100", rentangSkorOk);
    T("skor: lebih rendah dapat kelangkaan lebih tinggi",
      ctx.minEksemplar == lo->data.eksemplar && ctx.maxEksemplar == hi->data.eksemplar &&
      lo->data.skorKelangkaan > hi->data.skorKelangkaan);
    T("skor: tahun lebih baru dapat kebaruan lebih tinggi",
      hi->data.skorKebaruan > lo->data.skorKebaruan);
    T("skor: frekuensi lebih tinggi dapat skor lebih tinggi",
      hi->data.skorFrekuensi > lo->data.skorFrekuensi);

    std::vector<Candidate> ranking = buildRanking(head);
    T("ranking: 30 record VALID", ranking.size() == 30);
    bool urutanOk = true;
    for (size_t i = 0; i + 1 < ranking.size(); ++i) {
        if (!rankingLebihBaik(ranking[i], ranking[i + 1])) urutanOk = false;
    }
    T("ranking: urutan tie-break konsisten", urutanOk);

    clearList(head);
    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
