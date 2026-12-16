#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

struct Record {
    std::string id;
    std::string judul;
    std::string kategori;
    int tahunTerbit;
    int eksemplar;
    int kondisiFisik;
    int frekuensiPinjam;
    double trenPermintaan;
    int tingkatKebutuhan;
    std::string status;
    std::string dataOrigin;
    int seed;
};

static int clampInt(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double clampDouble(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static std::string pickKategori(std::mt19937 &rng) {
    // Weighted distribution: Buku teks & Fiksi common, Referensi/Majalah/Lainnya present
    std::discrete_distribution<int> dist({30, 20, 25, 15, 10}); // Buku teks, Referensi, Fiksi, Majalah, Lainnya
    const std::vector<std::string> opts = {"Buku teks", "Referensi", "Fiksi", "Majalah", "Lainnya"};
    return opts[static_cast<size_t>(dist(rng))];
}

static std::string makeJudul(std::mt19937 &rng, const std::string &kategori, int idx) {
    const std::vector<std::string> teks = {
        "Dasar Pemrograman", "Struktur Data", "Basis Data", "Jaringan Komputer",
        "Matematika Diskret", "Sistem Operasi", "Rekayasa Perangkat Lunak", "Algoritma Numerik"};
    const std::vector<std::string> ref = {
        "Ensiklopedia Sains", "Kamus Istilah Teknologi", "Atlas Data Nusantara",
        "Handbook Statistika", "Kompendium Riset", "Panduan Referensi Akademik"};
    const std::vector<std::string> fiksi = {
        "Lautan Pagi", "Jejak Senja", "Kota Tanpa Peta", "Cerita Pelangi",
        "Hutan Kata", "Pulang ke Dermaga", "Lentera Utara", "Mimpi di Perpustakaan"};
    const std::vector<std::string> maj = {
        "Wawasan Sains Edisi", "Majalah Literasi Edisi", "Buletin Teknologi Edisi",
        "Majalah Budaya Edisi", "Cakrawala Edukasi Edisi", "Info Pustaka Edisi"};
    const std::vector<std::string> lain = {
        "Catatan Praktik Lapangan", "Kumpulan Esai Ringan", "Panduan Hobi Kreatif",
        "Jurnal Kegiatan Komunitas", "Buku Agenda Belajar", "Monograf Singkat"};
    const std::vector<std::string> *pool = &lain;
    if (kategori == "Buku teks") pool = &teks;
    else if (kategori == "Referensi") pool = &ref;
    else if (kategori == "Fiksi") pool = &fiksi;
    else if (kategori == "Majalah") pool = &maj;
    std::uniform_int_distribution<int> pick(0, static_cast<int>(pool->size()) - 1);
    std::string base = (*pool)[static_cast<size_t>(pick(rng))];
    // add index suffix to keep titles unique/fiktif and traceable
    return base + " Vol " + std::to_string(idx);
}

int main(int argc, char *argv[]) {
    int seed = 42;
    if (argc >= 2) {
        seed = std::stoi(argv[1]);
    }

    std::mt19937 rng(static_cast<unsigned int>(seed));
    std::uniform_int_distribution<int> yearBase(1995, 2025);
    std::uniform_int_distribution<int> noiseSmall(-2, 2);
    std::uniform_int_distribution<int> noiseCopy(-1, 2);
    std::uniform_real_distribution<double> noiseTrend(-8.0, 8.0);
    std::uniform_int_distribution<int> noiseFreq(-10, 10);
    std::uniform_int_distribution<int> noiseCond(-1, 1);

    std::vector<Record> records;
    records.reserve(30);

    for (int i = 1; i <= 30; ++i) {
        Record r;
        char idbuf[16];
        std::snprintf(idbuf, sizeof(idbuf), "K09-%03d", i);
        r.id = idbuf;
        r.kategori = pickKategori(rng);
        r.judul = makeJudul(rng, r.kategori, i);

        // Tahun terbit: influenced by category (referensi/buku teks cenderung lebih baru, majalah bervariasi)
        int year = yearBase(rng);
        if (r.kategori == "Referensi") year += 3;
        if (r.kategori == "Buku teks") year += 2;
        if (r.kategori == "Majalah") year -= 1;
        if (r.kategori == "Fiksi") year += noiseSmall(rng);
        year = clampInt(year + noiseSmall(rng), 1990, 2026);
        r.tahunTerbit = year;

        // Kelangkaan (eksemplar): referensi cenderung sedikit, fiksi lebih banyak
        int copies = 4;
        if (r.kategori == "Referensi") copies = 2;
        else if (r.kategori == "Buku teks") copies = 3;
        else if (r.kategori == "Fiksi") copies = 6;
        else if (r.kategori == "Majalah") copies = 5;
        else copies = 4;
        copies = clampInt(copies + noiseCopy(rng), 1, 12);
        r.eksemplar = copies;

        // Frekuensi pinjam: dipengaruhi kategori dan kebaruan (lebih baru cenderung lebih sering), plus noise
        int baseFreq = 20;
        if (r.kategori == "Buku teks") baseFreq = 45;
        else if (r.kategori == "Referensi") baseFreq = 35;
        else if (r.kategori == "Fiksi") baseFreq = 30;
        else if (r.kategori == "Majalah") baseFreq = 15;
        else baseFreq = 12;
        int recencyBoost = (r.tahunTerbit - 2005) / 2; // newer => higher
        int freq = baseFreq + recencyBoost + noiseFreq(rng);
        freq = clampInt(freq, 0, 90);
        r.frekuensiPinjam = freq;

        // Tren permintaan (%): dipengaruhi frekuensi dan kebaruan, bisa negatif
        double trend = (r.frekuensiPinjam - 25) * 0.6 + (r.tahunTerbit - 2010) * 0.4 + noiseTrend(rng);
        trend = clampDouble(trend, -35.0, 45.0);
        // round to 1 decimal for readability
        trend = std::round(trend * 10.0) / 10.0;
        r.trenPermintaan = trend;

        // Kondisi fisik: buku lebih tua dan frekuensi tinggi cenderung lebih aus
        int age = 2026 - r.tahunTerbit;
        int cond = 4 - (age / 10); // newer -> better
        if (r.frekuensiPinjam > 50) cond -= 1; // heavy use wears
        cond = clampInt(cond + noiseCond(rng), 0, 4);
        r.kondisiFisik = cond;

        // Tingkat kebutuhan (0-4): dipengaruhi frekuensi tinggi, kelangkaan (eksemplar sedikit), kondisi buruk
        int need = 1;
        if (r.frekuensiPinjam >= 55) need += 2;
        else if (r.frekuensiPinjam >= 35) need += 1;
        if (r.eksemplar <= 2) need += 1;
        if (r.kondisiFisik <= 1) need += 1;
        if (r.trenPermintaan > 15.0) need += 1;
        need = clampInt(need + (noiseSmall(rng) > 1 ? 1 : 0), 0, 4);
        r.tingkatKebutuhan = need;

        r.status = "VALID";
        r.dataOrigin = "SYNTHETIC";
        r.seed = seed;
        records.push_back(r);
    }

    // Ensure some explicit boundary/edge coverage within VALID range by adjusting a few records deterministically.
    // This keeps data synthetic+reproducible while guaranteeing edge cases for testing.
    if (records.size() == 30) {
        records[0].tahunTerbit = 1990; records[0].kondisiFisik = 0; records[0].eksemplar = 1; records[0].frekuensiPinjam = 0; records[0].trenPermintaan = -20.0; records[0].tingkatKebutuhan = 0; records[0].kategori = "Majalah"; records[0].judul = "Majalah Arsip Awal Vol 1"; // lower bounds
        records[1].tahunTerbit = 2026; records[1].kondisiFisik = 4; records[1].eksemplar = 12; records[1].frekuensiPinjam = 90; records[1].trenPermintaan = 40.0; records[1].tingkatKebutuhan = 4; records[1].kategori = "Referensi"; records[1].judul = "Ensiklopedia Rujukan Mutakhir Vol 2"; // upper bounds
        records[2].kategori = "Buku teks"; records[2].judul = "Buku Teks Inti Vol 3";
        records[3].kategori = "Fiksi"; records[3].judul = "Fiksi Cerita Hangat Vol 4";
        records[4].kategori = "Lainnya"; records[4].judul = "Lainnya Catatan Umum Vol 5";
        // ensure one negative trend but valid remains
        if (records[5].trenPermintaan > -5.0) records[5].trenPermintaan = -12.5;
    }

    // Validate uniqueness and count
    for (size_t i = 0; i < records.size(); ++i) {
        for (size_t j = i + 1; j < records.size(); ++j) {
            if (records[i].id == records[j].id) {
                std::cerr << "Duplicate ID detected: " << records[i].id << "\n";
                return 2;
            }
        }
    }
    if (records.size() != 30) {
        std::cerr << "Record count is not 30: " << records.size() << "\n";
        return 3;
    }

    const std::string outPath = "data/dataset_synthetic.csv";
    std::ofstream out(outPath);
    if (!out) {
        std::cerr << "Failed to open output: " << outPath << "\n";
        return 1;
    }
    out << "id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed\n";
    out << std::fixed << std::setprecision(1);
    for (const auto &r : records) {
        out << r.id << ','
            << r.judul << ','
            << r.kategori << ','
            << r.tahunTerbit << ','
            << r.eksemplar << ','
            << r.kondisiFisik << ','
            << r.frekuensiPinjam << ','
            << r.trenPermintaan << ','
            << r.tingkatKebutuhan << ','
            << r.status << ','
            << r.dataOrigin << ','
            << r.seed << '\n';
    }
    out.close();

    std::cout << "OK: wrote " << records.size() << " records to " << outPath << " (seed=" << seed << ")\n";
    return 0;
}
