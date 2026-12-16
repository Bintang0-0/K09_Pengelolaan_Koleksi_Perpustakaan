#include "algorithms.h"
#include "linked_list.h"
#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

static bool containsIgnoreCase(const std::string& text, const std::string& keyword) {
    if (keyword.empty()) return true;
    if (keyword.size() > text.size()) return false;
    for (size_t i = 0; i + keyword.size() <= text.size(); ++i) {
        bool sama = true;
        for (size_t j = 0; j < keyword.size(); ++j) {
            unsigned char a = static_cast<unsigned char>(text[i + j]);
            unsigned char b = static_cast<unsigned char>(keyword[j]);
            if (std::tolower(a) != std::tolower(b)) { sama = false; break; }
        }
        if (sama) return true;
    }
    return false;
}

static void kosongkanSkor(Candidate& c) {
    c.skorKategori = 0.0;
    c.skorKebaruan = 0.0;
    c.skorKelangkaan = 0.0;
    c.skorKondisi = 0.0;
    c.skorFrekuensi = 0.0;
    c.skorTren = 0.0;
    c.skorKebutuhan = 0.0;
    c.m1 = 0.0;
    c.m2 = 0.0;
    c.s = 0.0;
}

double scoreBenefit(double x, double min, double max) {
    if (max == min) return 50.0;
    return 100.0 * (x - min) / (max - min);
}

double scoreCost(double x, double min, double max) {
    if (max == min) return 50.0;
    return 100.0 * (max - x) / (max - min);
}

double scoreLevel(int level) {
    return 25.0 * static_cast<double>(level);
}

double scoreKategori(const std::string& kategori) {
    if (kategori == "Buku teks") return 80.0;
    if (kategori == "Referensi") return 100.0;
    if (kategori == "Fiksi") return 40.0;
    if (kategori == "Majalah") return 30.0;
    if (kategori == "Lainnya") return 20.0;
    return 0.0;
}

ScoreContext buildScoreContext(Node* head) {
    ScoreContext ctx;
    bool pertama = true;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == Status::VALID) {
            if (pertama) {
                ctx.minTahun = ctx.maxTahun = cur->data.tahunTerbit;
                ctx.minEksemplar = ctx.maxEksemplar = cur->data.eksemplar;
                ctx.minFrekuensi = ctx.maxFrekuensi = cur->data.frekuensiPinjam;
                ctx.minTren = ctx.maxTren = cur->data.trenPermintaan;
                pertama = false;
            } else {
                if (cur->data.tahunTerbit < ctx.minTahun) ctx.minTahun = cur->data.tahunTerbit;
                if (cur->data.tahunTerbit > ctx.maxTahun) ctx.maxTahun = cur->data.tahunTerbit;
                if (cur->data.eksemplar < ctx.minEksemplar) ctx.minEksemplar = cur->data.eksemplar;
                if (cur->data.eksemplar > ctx.maxEksemplar) ctx.maxEksemplar = cur->data.eksemplar;
                if (cur->data.frekuensiPinjam < ctx.minFrekuensi) ctx.minFrekuensi = cur->data.frekuensiPinjam;
                if (cur->data.frekuensiPinjam > ctx.maxFrekuensi) ctx.maxFrekuensi = cur->data.frekuensiPinjam;
                if (cur->data.trenPermintaan < ctx.minTren) ctx.minTren = cur->data.trenPermintaan;
                if (cur->data.trenPermintaan > ctx.maxTren) ctx.maxTren = cur->data.trenPermintaan;
            }
            ++ctx.validCount;
        }
        cur = cur->next;
    }
    return ctx;
}

double hitungM1(const Candidate& c, const ScoreContext& ctx) {
    double kategori = scoreKategori(c.kategori);
    double kebaruan = scoreBenefit(static_cast<double>(c.tahunTerbit),
                                   static_cast<double>(ctx.minTahun), static_cast<double>(ctx.maxTahun));
    double kelangkaan = scoreCost(static_cast<double>(c.eksemplar),
                                  static_cast<double>(ctx.minEksemplar), static_cast<double>(ctx.maxEksemplar));
    double kondisi = scoreLevel(c.kondisiFisik);
    return 0.50 * kategori + 0.20 * kebaruan + 0.15 * kelangkaan + 0.15 * kondisi;
}

double hitungM2(const Candidate& c, const ScoreContext& ctx) {
    double frekuensi = scoreBenefit(static_cast<double>(c.frekuensiPinjam),
                                    static_cast<double>(ctx.minFrekuensi), static_cast<double>(ctx.maxFrekuensi));
    double tren = scoreBenefit(c.trenPermintaan, ctx.minTren, ctx.maxTren);
    double kebutuhan = scoreLevel(c.tingkatKebutuhan);
    return 0.50 * frekuensi + 0.30 * tren + 0.20 * kebutuhan;
}

double hitungS(Candidate& c, const ScoreContext& ctx) {
    if (c.status != Status::VALID) {
        kosongkanSkor(c);
        return 0.0;
    }
    c.skorKategori = scoreKategori(c.kategori);
    c.skorKebaruan = scoreBenefit(static_cast<double>(c.tahunTerbit),
                                  static_cast<double>(ctx.minTahun), static_cast<double>(ctx.maxTahun));
    c.skorKelangkaan = scoreCost(static_cast<double>(c.eksemplar),
                                 static_cast<double>(ctx.minEksemplar), static_cast<double>(ctx.maxEksemplar));
    c.skorKondisi = scoreLevel(c.kondisiFisik);
    c.skorFrekuensi = scoreBenefit(static_cast<double>(c.frekuensiPinjam),
                                   static_cast<double>(ctx.minFrekuensi), static_cast<double>(ctx.maxFrekuensi));
    c.skorTren = scoreBenefit(c.trenPermintaan, ctx.minTren, ctx.maxTren);
    c.skorKebutuhan = scoreLevel(c.tingkatKebutuhan);
    c.m1 = 0.50 * c.skorKategori + 0.20 * c.skorKebaruan + 0.15 * c.skorKelangkaan + 0.15 * c.skorKondisi;
    c.m2 = 0.50 * c.skorFrekuensi + 0.30 * c.skorTren + 0.20 * c.skorKebutuhan;
    c.s = 0.50 * c.m1 + 0.50 * c.m2;
    return c.s;
}

int hitungSemuaSkor(Node* head) {
    ScoreContext ctx = buildScoreContext(head);
    Node* cur = head;
    int dihitung = 0;
    while (cur != nullptr) {
        if (cur->data.status == Status::VALID) {
            hitungS(cur->data, ctx);
            ++dihitung;
        } else {
            kosongkanSkor(cur->data);
        }
        cur = cur->next;
    }
    return dihitung;
}

bool rankingLebihBaik(const Candidate& a, const Candidate& b) {
    if (a.s != b.s) return a.s > b.s;
    if (a.m1 != b.m1) return a.m1 > b.m1;
    return a.id < b.id;
}

void selectionSortRanking(std::vector<Candidate>& data) {
    for (size_t i = 0; i + 1 < data.size(); ++i) {
        size_t best = i;
        for (size_t j = i + 1; j < data.size(); ++j) {
            if (rankingLebihBaik(data[j], data[best])) best = j;
        }
        if (best != i) {
            Candidate temp = data[i];
            data[i] = data[best];
            data[best] = temp;
        }
    }
}

std::vector<Candidate> buildRanking(Node* head) {
    hitungSemuaSkor(head);
    std::vector<Candidate> hasil;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.status == Status::VALID) hasil.push_back(cur->data);
        cur = cur->next;
    }
    selectionSortRanking(hasil);
    return hasil;
}

Node* linearSearchById(Node* head, const std::string& id) {
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) return cur;
        cur = cur->next;
    }
    return nullptr;
}

std::vector<Node*> linearSearchByKategori(Node* head, const std::string& kategori) {
    std::vector<Node*> hasil;
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.kategori == kategori) hasil.push_back(cur);
        cur = cur->next;
    }
    return hasil;
}

std::vector<Node*> linearSearchByJudul(Node* head, const std::string& keyword) {
    std::vector<Node*> hasil;
    Node* cur = head;
    while (cur != nullptr) {
        if (containsIgnoreCase(cur->data.judul, keyword)) hasil.push_back(cur);
        cur = cur->next;
    }
    return hasil;
}

void showRanking(Node* head, int limit) {
    std::vector<Candidate> ranking = buildRanking(head);
    std::cout << "\n=== Ranking Prioritas (Selection Sort manual) ===\n";
    if (ranking.empty()) { std::cout << "(tidak ada record VALID)\n"; return; }
    std::cout << std::left << std::setw(4) << "No" << std::setw(10) << "ID"
              << std::setw(28) << "Judul" << std::setw(9) << "M1"
              << std::setw(9) << "M2" << std::setw(9) << "S" << '\n';
    std::cout << std::string(70, '-') << '\n';
    size_t n = ranking.size();
    if (limit > 0 && static_cast<size_t>(limit) < n) n = static_cast<size_t>(limit);
    for (size_t i = 0; i < n; ++i) {
        const Candidate& c = ranking[i];
        std::cout << std::left << std::setw(4) << (i + 1) << std::setw(10) << c.id
                  << std::setw(28) << (c.judul.size() > 26 ? c.judul.substr(0, 23) + "..." : c.judul)
                  << std::setw(9) << std::fixed << std::setprecision(2) << c.m1
                  << std::setw(9) << c.m2 << std::setw(9) << c.s << '\n';
    }
    std::cout << "Total VALID: " << ranking.size() << " (tampil " << n << ")\n";
}

void showSkorKomponen(Node* head, int limit) {
    std::vector<Candidate> ranking = buildRanking(head);
    std::cout << "\n=== Skor Komponen (VALID, urutan ranking) ===\n";
    if (ranking.empty()) { std::cout << "(tidak ada record VALID)\n"; return; }
    std::cout << std::left << std::setw(10) << "ID"
              << std::setw(9) << "Kategori" << std::setw(9) << "Kebaruan"
              << std::setw(9) << "Langka" << std::setw(9) << "Kondisi"
              << std::setw(9) << "Frek" << std::setw(9) << "Tren"
              << std::setw(9) << "Kebutuh" << std::setw(9) << "M1"
              << std::setw(9) << "M2" << std::setw(9) << "S" << '\n';
    std::cout << std::string(110, '-') << '\n';
    size_t n = ranking.size();
    if (limit > 0 && static_cast<size_t>(limit) < n) n = static_cast<size_t>(limit);
    for (size_t i = 0; i < n; ++i) {
        const Candidate& c = ranking[i];
        std::cout << std::left << std::setw(10) << c.id
                  << std::fixed << std::setprecision(2)
                  << std::setw(9) << c.skorKategori
                  << std::setw(9) << c.skorKebaruan
                  << std::setw(9) << c.skorKelangkaan
                  << std::setw(9) << c.skorKondisi
                  << std::setw(9) << c.skorFrekuensi
                  << std::setw(9) << c.skorTren
                  << std::setw(9) << c.skorKebutuhan
                  << std::setw(9) << c.m1
                  << std::setw(9) << c.m2
                  << std::setw(9) << c.s << '\n';
    }
    std::cout << "Total VALID: " << ranking.size() << " (tampil " << n << ")\n";
    std::cout << "Skor internal tidak dibulatkan sebelum agregasi; tampil 2 desimal.\n";
}

void showExcluded(Node* head) {
    std::cout << "\n=== Record Tidak Masuk Ranking ===\n";
    int incomplete = 0, invalid = 0;
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        if (c.status != Status::VALID) {
            if (c.status == Status::DATA_INCOMPLETE) ++incomplete;
            else ++invalid;
            std::cout << c.id << " | " << statusToString(c.status)
                      << " | alasan: " << (c.alasanStatus.empty() ? "tidak dicantumkan" : c.alasanStatus)
                      << " | tidak dihitung & tidak diranking\n";
        }
        cur = cur->next;
    }
    std::cout << "Ringkasan: DATA_INCOMPLETE=" << incomplete << ", INVALID=" << invalid << "\n";
    if (incomplete + invalid == 0) std::cout << "(tidak ada record non-VALID)\n";
}
