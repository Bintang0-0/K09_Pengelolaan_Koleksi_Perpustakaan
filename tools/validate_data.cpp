#include "../src/validation.h"
#include <iomanip>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::string path = "data/dataset_synthetic.csv";
    if (argc >= 2) path = argv[1];
    ValidationReport report;
    bool ok = validateDataset(path, report);

    std::cout << "=== VALIDASI DATA K09 ===\n";
    std::cout << "File: " << path << '\n';
    std::cout << "Header: " << (report.headerOk ? "PASS" : "FAIL") << '\n';
    std::cout << "Baris data: " << report.dataRows << '\n';
    std::cout << "ID unik: " << report.uniqueIds << " | duplikat: " << report.duplicateIds << '\n';
    std::cout << "Tipe salah: " << report.badTypes << " | rentang salah: " << report.badRanges << '\n';
    std::cout << "Kategori salah: " << report.badCategories << " | status bukan VALID: " << report.badStatus << '\n';
    std::cout << "Origin/seed salah: " << report.badOriginSeed << " | turunan tidak konsisten: " << report.badDerived << '\n';
    std::cout << "max==min: " << report.zeroDenominators << " | normalisasi mismatch: " << report.normalizationMismatch << '\n';
    std::cout << "Issues: " << (report.issues.empty() ? "tidak ada" : "") << '\n';
    for (size_t i = 0; i < report.issues.size(); ++i) std::cout << "  - " << report.issues[i] << '\n';

    std::cout << "\n=== STATISTIK DESKRIPTIF ===\n";
    std::cout << "indikator;n;min;max;mean;median;q1;q3;outlier;id_outlier\n";
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < report.stats.size(); ++i) {
        const ColumnStats& s = report.stats[i];
        std::cout << s.name << ';' << s.count << ';' << s.min << ';' << s.max << ';'
                  << s.mean << ';' << s.median << ';' << s.q1 << ';' << s.q3 << ';'
                  << s.outliers << ';' << s.outlierIds << '\n';
    }

    std::cout << "\n=== FREKUENSI KATEGORI ===\n";
    for (size_t i = 0; i < report.kategoriFreq.size(); ++i) {
        std::cout << report.kategoriFreq[i].kategori << ';' << report.kategoriFreq[i].count << '\n';
    }
    std::cout << "=== FREKUENSI STATUS ===\n";
    for (std::map<std::string, int>::const_iterator it = report.statusFreq.begin(); it != report.statusFreq.end(); ++it) {
        std::cout << it->first << ';' << it->second << '\n';
    }

    std::cout << "\n=== HUBUNGAN SINTETIS (karakteristik data, bukan bukti empiris/kausal) ===\n";
    for (size_t i = 0; i < report.relationNotes.size(); ++i) std::cout << "- " << report.relationNotes[i] << '\n';

    std::cout << "\n=== SENSITIVITAS WHAT-IF (bobot baseline tidak diubah) ===\n";
    std::cout << "baseline_top5;";
    for (size_t i = 0; i < report.baselineTop5.size(); ++i) {
        if (i != 0) std::cout << ',';
        std::cout << report.baselineTop5[i];
    }
    std::cout << '\n';
    std::cout << "skenario;bobot;top5;top5_berubah;pergeseran_peringkat_maks;mean_s\n";
    for (size_t i = 0; i < report.scenarios.size(); ++i) {
        const SensitivityScenario& sc = report.scenarios[i];
        std::cout << sc.name << ';' << sc.weights << ';';
        for (size_t j = 0; j < sc.top5.size(); ++j) {
            if (j != 0) std::cout << ',';
            std::cout << sc.top5[j];
        }
        std::cout << ';' << sc.top5Diff << ';' << sc.maxRankShift << ';' << std::fixed << std::setprecision(2) << sc.meanS << '\n';
    }

    std::cout << "\n=== HASIL ===\n";
    std::cout << "VALIDATION=" << (ok ? "PASS" : "FAIL") << '\n';
    return ok ? 0 : 1;
}
