#include "../src/validation.h"
#include "../src/algorithms.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)

int main() {
    std::cout << "=== Test Validator & Sensitivitas K09 ===\n";

    ValidationReport r;
    bool ok = validateDataset("data/dataset_synthetic.csv", r);
    T("dataset valid: hasil akhir", ok && r.allValid);
    T("dataset valid: header", r.headerOk);
    T("dataset valid: 30 baris", r.dataRows == 30);
    T("dataset valid: 30 ID unik", r.uniqueIds == 30 && r.duplicateIds == 0);
    T("dataset valid: tanpa error struktural", r.badTypes == 0 && r.badRanges == 0 && r.badCategories == 0 && r.badStatus == 0 && r.badOriginSeed == 0);
    T("dataset valid: turunan konsisten", r.badDerived == 0 && r.normalizationMismatch == 0 && r.zeroDenominators == 0);
    T("dataset valid: tanpa issue", r.issues.empty());
    T("statistik: 16 indikator", r.stats.size() == 16);
    bool semua30 = true;
    for (size_t i = 0; i < r.stats.size(); ++i) if (r.stats[i].count != 30) semua30 = false;
    T("statistik: tiap indikator n=30", semua30);
    T("statistik: tahun 1990-2026", r.stats[0].min == 1990 && r.stats[0].max == 2026);
    T("statistik: eksemplar 1-12", r.stats[1].min == 1 && r.stats[1].max == 12);
    T("statistik: frekuensi 0-90", r.stats[3].min == 0 && r.stats[3].max == 90);
    T("statistik: tren -20 sampai 40", std::fabs(r.stats[4].min + 20.0) < 1e-9 && std::fabs(r.stats[4].max - 40.0) < 1e-9);
    T("statistik: mean/median terisi", r.stats[15].mean > 0.0 && r.stats[15].median > 0.0);
    int totalKat = 0;
    for (size_t i = 0; i < r.kategoriFreq.size(); ++i) totalKat += r.kategoriFreq[i].count;
    T("frekuensi: 5 kategori berjumlah 30", r.kategoriFreq.size() == 5 && totalKat == 30);
    T("frekuensi: status VALID 30", r.statusFreq["VALID"] == 30);
    T("relasi: tiga catatan sintetis", r.relationNotes.size() == 3);
    T("sensitivitas: 5 skenario", r.scenarios.size() == 5);
    T("sensitivitas: baseline top5 sama", r.baselineTop5.size() == 5 && r.scenarios[0].top5Diff == 0 && r.scenarios[0].maxRankShift == 0);
    bool meanOk = true;
    for (size_t i = 0; i < r.scenarios.size(); ++i) {
        if (r.scenarios[i].top5.size() != 5 || r.scenarios[i].meanS < 0.0 || r.scenarios[i].meanS > 100.0) meanOk = false;
        if (r.scenarios[i].weights.find("M1=") == std::string::npos) meanOk = false;
    }
    T("sensitivitas: tiap skenario valid", meanOk);
    T("max==min: BENEFIT 50", scoreBenefit(7.0, 7.0, 7.0) == 50.0);
    T("max==min: COST 50", scoreCost(7.0, 7.0, 7.0) == 50.0);

    const char* badPath = "/tmp/k09_validate_bad.csv";
    {
        std::ofstream out(badPath);
        out << "id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed\n";
        out << "K09-001,Satu,Referensi,2019,2,3,10,1.5,2,VALID,SYNTHETIC,42\n";
        out << "K09-001,Dua,Fiksi,1800,2,3,10,1.5,2,VALID,SYNTHETIC,42\n";
        out << "K09-003,Tiga,Komik,abc,2,3,10,1.5,2,INVALID,REAL,7\n";
    }
    ValidationReport bad;
    bool badOk = validateDataset(badPath, bad);
    T("file rusak: ditolak", !badOk && !bad.allValid);
    T("file rusak: header benar", bad.headerOk);
    T("file rusak: jumlah baris tercatat", bad.dataRows == 3);
    T("file rusak: duplikat terdeteksi", bad.duplicateIds == 1);
    T("file rusak: tipe/rentang/kategori/status terdeteksi",
      bad.badTypes > 0 && bad.badRanges > 0 && bad.badCategories > 0 && bad.badStatus > 0 && bad.badOriginSeed > 0);
    T("file rusak: issue dicatat", !bad.issues.empty());
    std::remove(badPath);

    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
