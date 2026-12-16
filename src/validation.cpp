#include "validation.h"
#include "algorithms.h"
#include "linked_list.h"
#include <cerrno>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

const char* HEADER = "id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed";

struct WeightSet {
    double kat = 0.0;
    double tahun = 0.0;
    double eks = 0.0;
    double kond = 0.0;
    double freq = 0.0;
    double tren = 0.0;
    double butuh = 0.0;
    double finalM1 = 0.5;
};

std::string trim(const std::string& s) {
    size_t a = 0;
    size_t b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool inQuote = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (inQuote) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
                else inQuote = false;
            } else {
                cur += ch;
            }
        } else {
            if (ch == '"') inQuote = true;
            else if (ch == ',') { out.push_back(cur); cur.clear(); }
            else cur += ch;
        }
    }
    out.push_back(cur);
    return out;
}

bool parseIntStrict(const std::string& raw, int& out) {
    std::string s = trim(raw);
    if (s.empty()) return false;
    size_t i = 0;
    if (s[0] == '+' || s[0] == '-') i = 1;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    try {
        size_t idx = 0;
        long v = std::stol(s, &idx);
        if (idx != s.size() || v < -2147483647L || v > 2147483647L) return false;
        out = static_cast<int>(v);
        return true;
    } catch (...) { return false; }
}

bool parseDoubleStrict(const std::string& raw, double& out) {
    std::string s = trim(raw);
    if (s.empty()) return false;
    char* end = nullptr;
    errno = 0;
    out = std::strtod(s.c_str(), &end);
    return end != s.c_str() && *end == '\0' && errno != ERANGE;
}

bool knownCategory(const std::string& s) {
    return s == "Buku teks" || s == "Referensi" || s == "Fiksi" || s == "Majalah" || s == "Lainnya";
}

bool knownStatus(const std::string& s) {
    return s == "VALID" || s == "DATA_INCOMPLETE" || s == "INVALID";
}

bool validId(const std::string& s) {
    if (s.size() != 7 || s.substr(0, 4) != "K09-") return false;
    for (size_t i = 4; i < s.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    int n = std::stoi(s.substr(4));
    return n >= 1 && n <= 30;
}

void addIssue(ValidationReport& report, const std::string& msg) {
    if (report.issues.size() < 40) report.issues.push_back(msg);
}

void stripCr(std::string& line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
}

void validateStructure(const std::string& path, ValidationReport& report) {
    std::ifstream in(path);
    if (!in.is_open()) {
        addIssue(report, "file tidak dapat dibuka: " + path);
        return;
    }
    std::string line;
    if (!std::getline(in, line)) {
        addIssue(report, "file kosong: " + path);
        return;
    }
    stripCr(line);
    report.headerOk = (line == HEADER);
    if (!report.headerOk) addIssue(report, "header tidak sesuai data dictionary");

    std::set<std::string> ids;
    while (std::getline(in, line)) {
        stripCr(line);
        if (trim(line).empty()) continue;
        report.dataRows++;
        std::vector<std::string> c = splitCsv(line);
        if (c.size() != 12) {
            report.badTypes++;
            addIssue(report, "baris " + std::to_string(report.dataRows) + ": jumlah kolom " + std::to_string(c.size()));
            continue;
        }
        std::string id = trim(c[0]);
        std::string judul = trim(c[1]);
        std::string kategori = trim(c[2]);
        std::string status = trim(c[9]);
        std::string origin = trim(c[10]);
        int seed = 0;
        if (!validId(id)) { report.badTypes++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": ID bukan K09-001..030"); }
        if (judul.empty()) { report.badTypes++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": judul kosong"); }
        if (ids.count(id) != 0) { report.duplicateIds++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": ID duplikat " + id); }
        else ids.insert(id);
        if (!knownCategory(kategori)) { report.badCategories++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": kategori tidak dikenal"); }
        if (!knownStatus(status) || status != "VALID") { report.badStatus++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": status bukan VALID"); }
        if (origin != "SYNTHETIC" || !parseIntStrict(c[11], seed) || seed != 42) {
            report.badOriginSeed++;
            addIssue(report, "baris " + std::to_string(report.dataRows) + ": origin/seed bukan SYNTHETIC/42");
        }

        int tahun = 0, eks = 0, kond = 0, freq = 0, butuh = 0;
        double tren = 0.0;
        bool typesOk = parseIntStrict(c[3], tahun) && parseIntStrict(c[4], eks) &&
                       parseIntStrict(c[5], kond) && parseIntStrict(c[6], freq) &&
                       parseDoubleStrict(c[7], tren) && parseIntStrict(c[8], butuh);
        if (!typesOk) { report.badTypes++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": tipe numerik tidak valid"); }
        bool rangesOk = tahun >= 1990 && tahun <= 2026 && eks >= 1 && eks <= 12 &&
                        kond >= 0 && kond <= 4 && freq >= 0 && freq <= 90 &&
                        tren >= -35.0 && tren <= 45.0 && butuh >= 0 && butuh <= 4;
        if (typesOk && !rangesOk) { report.badRanges++; addIssue(report, "baris " + std::to_string(report.dataRows) + ": nilai di luar rentang"); }
    }
    report.uniqueIds = static_cast<int>(ids.size());
    if (report.dataRows != 30) addIssue(report, "jumlah baris data " + std::to_string(report.dataRows) + " (harus 30)");
}

void manualSort(std::vector<double>& v) {
    for (size_t i = 0; i + 1 < v.size(); ++i) {
        size_t best = i;
        for (size_t j = i + 1; j < v.size(); ++j) if (v[j] < v[best]) best = j;
        if (best != i) {
            double tmp = v[i];
            v[i] = v[best];
            v[best] = tmp;
        }
    }
}

double quantile(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    double pos = p * static_cast<double>(sorted.size() - 1);
    size_t lo = static_cast<size_t>(std::floor(pos));
    size_t hi = static_cast<size_t>(std::ceil(pos));
    if (lo == hi) return sorted[lo];
    double frac = pos - static_cast<double>(lo);
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

ColumnStats buildStats(const std::string& name, const std::vector<double>& values, const std::vector<std::string>& ids) {
    ColumnStats st;
    st.name = name;
    st.count = static_cast<int>(values.size());
    if (values.empty()) return st;
    std::vector<double> sorted = values;
    manualSort(sorted);
    st.min = sorted.front();
    st.max = sorted.back();
    double sum = 0.0;
    for (double v : values) sum += v;
    st.mean = sum / static_cast<double>(values.size());
    st.median = quantile(sorted, 0.5);
    st.q1 = quantile(sorted, 0.25);
    st.q3 = quantile(sorted, 0.75);
    double iqr = st.q3 - st.q1;
    double low = st.q1 - 1.5 * iqr;
    double high = st.q3 + 1.5 * iqr;
    std::ostringstream oss;
    for (size_t i = 0; i < values.size(); ++i) {
        if (values[i] < low || values[i] > high) {
            st.outliers++;
            if (!oss.str().empty()) oss << ',';
            oss << (i < ids.size() ? ids[i] : "?");
        }
    }
    st.outlierIds = oss.str();
    return st;
}

bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

void collectIds(Node* head, std::vector<std::string>& ids) {
    Node* cur = head;
    while (cur != nullptr) {
        ids.push_back(cur->data.id);
        cur = cur->next;
    }
}

void checkDerived(Node* head, const ScoreContext& ctx, ValidationReport& report) {
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        if (c.status == Status::VALID) {
            double k1 = 0.50 * c.skorKategori + 0.20 * c.skorKebaruan + 0.15 * c.skorKelangkaan + 0.15 * c.skorKondisi;
            double k2 = 0.50 * c.skorFrekuensi + 0.30 * c.skorTren + 0.20 * c.skorKebutuhan;
            double k3 = 0.50 * c.m1 + 0.50 * c.m2;
            bool ok = near(k1, c.m1) && near(k2, c.m2) && near(k3, c.s) &&
                      near(c.m1, hitungM1(c, ctx)) && near(c.m2, hitungM2(c, ctx));
            if (!ok) {
                report.badDerived++;
                addIssue(report, "skor turutan tidak konsisten untuk " + c.id);
            }
        }
        cur = cur->next;
    }
}

void checkNormalization(Node* head, const ScoreContext& ctx, ValidationReport& report) {
    if (ctx.minTahun == ctx.maxTahun || ctx.minEksemplar == ctx.maxEksemplar ||
        ctx.minFrekuensi == ctx.maxFrekuensi || ctx.minTren == ctx.maxTren) {
        report.zeroDenominators++;
    }
    struct Dimension {
        std::string name;
        int kind;
        double min;
        double max;
        double(*score)(double, double, double);
    };
    Dimension dims[] = {
        {"tahun_terbit", 1, static_cast<double>(ctx.minTahun), static_cast<double>(ctx.maxTahun), scoreBenefit},
        {"eksemplar", 0, static_cast<double>(ctx.minEksemplar), static_cast<double>(ctx.maxEksemplar), scoreCost},
        {"frekuensi_pinjam", 1, static_cast<double>(ctx.minFrekuensi), static_cast<double>(ctx.maxFrekuensi), scoreBenefit},
        {"tren_permintaan", 1, ctx.minTren, ctx.maxTren, scoreBenefit}
    };
    for (const Dimension& d : dims) {
        if (d.min == d.max) continue;
        std::string minId, maxId;
        double minVal = 0.0, maxVal = 0.0;
        bool first = true;
        Node* cur = head;
        while (cur != nullptr) {
            if (cur->data.status == Status::VALID) {
                double v = 0.0;
                if (d.name == "tahun_terbit") v = cur->data.tahunTerbit;
                else if (d.name == "eksemplar") v = cur->data.eksemplar;
                else if (d.name == "frekuensi_pinjam") v = cur->data.frekuensiPinjam;
                else v = cur->data.trenPermintaan;
                if (first || v < minVal) { minVal = v; minId = cur->data.id; }
                if (first || v > maxVal) { maxVal = v; maxId = cur->data.id; }
                first = false;
            }
            cur = cur->next;
        }
        Node* lo = findById(head, minId);
        Node* hi = findById(head, maxId);
        if (!lo || !hi) continue;
        double scoreLo = 0.0, scoreHi = 0.0;
        if (d.name == "tahun_terbit") { scoreLo = lo->data.skorKebaruan; scoreHi = hi->data.skorKebaruan; }
        else if (d.name == "eksemplar") { scoreLo = lo->data.skorKelangkaan; scoreHi = hi->data.skorKelangkaan; }
        else if (d.name == "frekuensi_pinjam") { scoreLo = lo->data.skorFrekuensi; scoreHi = hi->data.skorFrekuensi; }
        else { scoreLo = lo->data.skorTren; scoreHi = hi->data.skorTren; }
        double expectLo = d.score(minVal, d.min, d.max);
        double expectHi = d.score(maxVal, d.min, d.max);
        if (!near(scoreLo, expectLo) || !near(scoreHi, expectHi)) {
            report.normalizationMismatch++;
            addIssue(report, "normalisasi " + d.name + " tidak sesuai endpoint");
        }
    }
}

std::vector<WeightSet> scenarioWeights() {
    std::vector<WeightSet> out;
    WeightSet base;
    base.kat = 50; base.tahun = 20; base.eks = 15; base.kond = 15;
    base.freq = 50; base.tren = 30; base.butuh = 20; base.finalM1 = 50;
    out.push_back(base);
    WeightSet m1Heavy = base;
    m1Heavy.finalM1 = 70;
    out.push_back(m1Heavy);
    WeightSet m2Heavy = base;
    m2Heavy.finalM1 = 30;
    out.push_back(m2Heavy);
    WeightSet katShift = base;
    katShift.kat = 40; katShift.tahun = 30; katShift.eks = 15; katShift.kond = 15;
    out.push_back(katShift);
    WeightSet trenShift = base;
    trenShift.freq = 40; trenShift.tren = 40; trenShift.butuh = 20;
    out.push_back(trenShift);
    return out;
}

std::string weightDescription(const WeightSet& w) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(0)
        << "M1=" << w.kat << '/' << w.tahun << '/' << w.eks << '/' << w.kond
        << ",M2=" << w.freq << '/' << w.tren << '/' << w.butuh
        << ",final=" << w.finalM1 << '/' << (100 - w.finalM1);
    return oss.str();
}

int rankOf(const std::map<std::string, int>& ranks, const std::string& id) {
    std::map<std::string, int>::const_iterator it = ranks.find(id);
    return it == ranks.end() ? -1 : it->second;
}

void buildScenario(const WeightSet& w, const std::string& name, Node* head,
                   const std::map<std::string, int>& baseRank,
                   const std::vector<std::string>& baseTop5,
                   ValidationReport& report) {
    double sumM1 = w.kat + w.tahun + w.eks + w.kond;
    double sumM2 = w.freq + w.tren + w.butuh;
    if (!near(sumM1, 100.0) || !near(sumM2, 100.0)) {
        addIssue(report, "bobot skenario " + name + " tidak berjumlah 100%");
        return;
    }
    std::vector<Candidate> rows;
    Node* cur = head;
    while (cur != nullptr) { rows.push_back(cur->data); cur = cur->next; }
    double total = 0.0;
    for (size_t i = 0; i < rows.size(); ++i) {
        double m1 = (w.kat / 100.0) * rows[i].skorKategori + (w.tahun / 100.0) * rows[i].skorKebaruan +
                    (w.eks / 100.0) * rows[i].skorKelangkaan + (w.kond / 100.0) * rows[i].skorKondisi;
        double m2 = (w.freq / 100.0) * rows[i].skorFrekuensi + (w.tren / 100.0) * rows[i].skorTren +
                    (w.butuh / 100.0) * rows[i].skorKebutuhan;
        rows[i].m1 = m1;
        rows[i].m2 = m2;
        rows[i].s = (w.finalM1 / 100.0) * m1 + ((100.0 - w.finalM1) / 100.0) * m2;
        total += rows[i].s;
    }
    selectionSortRanking(rows);
    SensitivityScenario result;
    result.name = name;
    result.weights = weightDescription(w);
    result.meanS = rows.empty() ? 0.0 : total / static_cast<double>(rows.size());
    std::map<std::string, int> newRank;
    for (size_t i = 0; i < rows.size(); ++i) {
        newRank[rows[i].id] = static_cast<int>(i) + 1;
        if (i < 5) result.top5.push_back(rows[i].id);
    }
    for (size_t i = 0; i < result.top5.size(); ++i) {
        if (i >= baseTop5.size() || result.top5[i] != baseTop5[i]) result.top5Diff++;
    }
    for (std::map<std::string, int>::const_iterator it = newRank.begin(); it != newRank.end(); ++it) {
        int oldRank = rankOf(baseRank, it->first);
        if (oldRank > 0) {
            int diff = it->second - oldRank;
            if (diff < 0) diff = -diff;
            if (diff > result.maxRankShift) result.maxRankShift = diff;
        }
    }
    report.scenarios.push_back(result);
}

void analyzeRelations(Node* head, ValidationReport& report) {
    int nHigh = 0, nLow = 0, nOld = 0, nNew = 0, nFew = 0, nMany = 0;
    double highTren = 0.0, lowTren = 0.0, oldCond = 0.0, newCond = 0.0, fewNeed = 0.0, manyNeed = 0.0;
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        if (c.frekuensiPinjam >= 50) { nHigh++; highTren += c.trenPermintaan; }
        if (c.frekuensiPinjam <= 20) { nLow++; lowTren += c.trenPermintaan; }
        if (c.tahunTerbit <= 2005) { nOld++; oldCond += c.kondisiFisik; }
        if (c.tahunTerbit >= 2015) { nNew++; newCond += c.kondisiFisik; }
        if (c.eksemplar <= 2) { nFew++; fewNeed += c.tingkatKebutuhan; }
        if (c.eksemplar >= 8) { nMany++; manyNeed += c.tingkatKebutuhan; }
        cur = cur->next;
    }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "freq>=50 (n=" << nHigh << ") rata-rata tren=" << (nHigh ? highTren / nHigh : 0.0)
        << "% vs freq<=20 (n=" << nLow << ") rata-rata tren=" << (nLow ? lowTren / nLow : 0.0) << '%';
    report.relationNotes.push_back(oss.str());

    std::ostringstream o2;
    o2 << std::fixed << std::setprecision(2);
    o2 << "tahun<=2005 (n=" << nOld << ") rata-rata kondisi=" << (nOld ? oldCond / nOld : 0.0)
       << " vs tahun>=2015 (n=" << nNew << ") rata-rata kondisi=" << (nNew ? newCond / nNew : 0.0);
    report.relationNotes.push_back(o2.str());

    std::ostringstream o3;
    o3 << std::fixed << std::setprecision(2);
    o3 << "eksemplar<=2 (n=" << nFew << ") rata-rata kebutuhan=" << (nFew ? fewNeed / nFew : 0.0)
       << " vs eksemplar>=8 (n=" << nMany << ") rata-rata kebutuhan=" << (nMany ? manyNeed / nMany : 0.0);
    report.relationNotes.push_back(o3.str());
}

}

bool validateDataset(const std::string& path, ValidationReport& report) {
    ValidationReport r;
    validateStructure(path, r);

    Node* head = nullptr;
    LoadReport loaded = loadCsv(path, head, true);
    if (loaded.totalRows != r.dataRows || loaded.loaded != r.dataRows || loaded.failed != 0) {
        addIssue(r, "loadCsv tidak sejalan dengan validator struktural");
    }

    r.allValid = r.headerOk && r.dataRows == 30 && r.uniqueIds == 30 && r.duplicateIds == 0 &&
                 r.badTypes == 0 && r.badRanges == 0 && r.badCategories == 0 && r.badStatus == 0 &&
                 r.badOriginSeed == 0 && loaded.loaded == 30 && loaded.failed == 0;

    hitungSemuaSkor(head);
    ScoreContext ctx = buildScoreContext(head);
    std::vector<std::string> ids;
    collectIds(head, ids);

    std::vector<double> tahun, eks, kond, freq, tren, butuh;
    std::vector<double> skKat, skTahun, skEks, skKond, skFreq, skTren, skButuh, m1s, m2s, ss;
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        tahun.push_back(c.tahunTerbit);
        eks.push_back(c.eksemplar);
        kond.push_back(c.kondisiFisik);
        freq.push_back(c.frekuensiPinjam);
        tren.push_back(c.trenPermintaan);
        butuh.push_back(c.tingkatKebutuhan);
        skKat.push_back(c.skorKategori);
        skTahun.push_back(c.skorKebaruan);
        skEks.push_back(c.skorKelangkaan);
        skKond.push_back(c.skorKondisi);
        skFreq.push_back(c.skorFrekuensi);
        skTren.push_back(c.skorTren);
        skButuh.push_back(c.skorKebutuhan);
        m1s.push_back(c.m1);
        m2s.push_back(c.m2);
        ss.push_back(c.s);
        r.kategoriFreq.push_back({c.kategori, 0});
        r.statusFreq[statusToString(c.status)]++;
        cur = cur->next;
    }

    r.stats.push_back(buildStats("tahun_terbit", tahun, ids));
    r.stats.push_back(buildStats("eksemplar", eks, ids));
    r.stats.push_back(buildStats("kondisi_fisik", kond, ids));
    r.stats.push_back(buildStats("frekuensi_pinjam", freq, ids));
    r.stats.push_back(buildStats("tren_permintaan", tren, ids));
    r.stats.push_back(buildStats("tingkat_kebutuhan", butuh, ids));
    r.stats.push_back(buildStats("skor_kategori", skKat, ids));
    r.stats.push_back(buildStats("skor_kebaruan", skTahun, ids));
    r.stats.push_back(buildStats("skor_kelangkaan", skEks, ids));
    r.stats.push_back(buildStats("skor_kondisi", skKond, ids));
    r.stats.push_back(buildStats("skor_frekuensi", skFreq, ids));
    r.stats.push_back(buildStats("skor_tren", skTren, ids));
    r.stats.push_back(buildStats("skor_kebutuhan", skButuh, ids));
    r.stats.push_back(buildStats("m1", m1s, ids));
    r.stats.push_back(buildStats("m2", m2s, ids));
    r.stats.push_back(buildStats("s", ss, ids));

    std::map<std::string, int> freqKat;
    for (size_t i = 0; i < r.kategoriFreq.size(); ++i) freqKat[r.kategoriFreq[i].kategori]++;
    r.kategoriFreq.clear();
    for (std::map<std::string, int>::const_iterator it = freqKat.begin(); it != freqKat.end(); ++it) {
        r.kategoriFreq.push_back({it->first, it->second});
    }

    checkDerived(head, ctx, r);
    checkNormalization(head, ctx, r);
    r.allValid = r.allValid && r.badDerived == 0 && r.zeroDenominators == 0 && r.normalizationMismatch == 0;

    std::vector<Candidate> base = buildRanking(head);
    std::map<std::string, int> baseRank;
    for (size_t i = 0; i < base.size(); ++i) {
        baseRank[base[i].id] = static_cast<int>(i) + 1;
        if (i < 5) r.baselineTop5.push_back(base[i].id);
    }
    std::vector<WeightSet> weights = scenarioWeights();
    std::string names[] = {"baseline", "final_M1_70", "final_M2_70", "M1_kategori_40", "M2_tren_40"};
    for (size_t i = 0; i < weights.size(); ++i) {
        buildScenario(weights[i], names[i], head, baseRank, r.baselineTop5, r);
    }
    if (!r.scenarios.empty() && (r.scenarios[0].top5Diff != 0 || r.scenarios[0].maxRankShift != 0)) {
        addIssue(r, "skenario baseline tidak cocok dengan buildRanking");
        r.allValid = false;
    }

    analyzeRelations(head, r);
    clearList(head);
    report = r;
    return r.allValid;
}
