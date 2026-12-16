#include "linked_list.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <vector>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <limits>

static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

static bool isEmptyField(const std::string& s) {
    std::string t = trim(s);
    return t.empty() || t == "N/A" || t == "NA" || t == "-" || t == "null";
}

static bool isKnownCategory(const std::string& k) {
    return k == "Buku teks" || k == "Referensi" || k == "Fiksi" || k == "Majalah" || k == "Lainnya";
}

static bool parseIntStrict(const std::string& s, int& out) {
    std::string t = trim(s);
    if (t.empty()) return false;
    size_t i = 0;
    if (t[i] == '+' || t[i] == '-') i++;
    if (i >= t.size()) return false;
    for (; i < t.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(t[i]))) return false;
    try {
        size_t idx = 0;
        long v = std::stol(t, &idx);
        if (idx != t.size()) return false;
        out = static_cast<int>(v);
        return true;
    } catch (...) { return false; }
}

static bool parseDoubleStrict(const std::string& s, double& out) {
    std::string t = trim(s);
    if (t.empty()) return false;
    char* end = nullptr;
    errno = 0;
    out = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end != '\0' || errno == ERANGE) return false;
    return true;
}

Node* insertBack(Node*& head, const Candidate& c) {
    Node* n = new Node(c);
    if (head == nullptr) { head = n; return n; }
    Node* cur = head;
    while (cur->next != nullptr) cur = cur->next;
    cur->next = n;
    return n;
}

Node* insertFront(Node*& head, const Candidate& c) {
    Node* n = new Node(c);
    n->next = head;
    head = n;
    return n;
}

Node* findById(Node* head, const std::string& id) {
    Node* cur = head;
    while (cur != nullptr) {
        if (cur->data.id == id) return cur;
        cur = cur->next;
    }
    return nullptr;
}

bool idExists(Node* head, const std::string& id) {
    return findById(head, id) != nullptr;
}

bool updateById(Node* head, const std::string& id, const Candidate& updated) {
    Node* node = findById(head, id);
    if (node == nullptr) return false;
    Candidate c = updated;
    c.id = id; // ID tidak diubah lewat update
    node->data = c;
    return true;
}

bool deleteById(Node*& head, const std::string& id, Candidate* deletedOut) {
    if (head == nullptr) return false;
    if (head->data.id == id) {
        Node* target = head;
        if (deletedOut) *deletedOut = target->data;
        head = head->next;
        delete target;
        target = nullptr;
        return true;
    }
    Node* prev = head;
    Node* cur = head->next;
    while (cur != nullptr) {
        if (cur->data.id == id) {
            if (deletedOut) *deletedOut = cur->data;
            prev->next = cur->next;
            delete cur;
            cur = nullptr;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

Node* copyList(Node* head) {
    Node* result = nullptr;
    Node* cur = head;
    while (cur != nullptr) {
        insertBack(result, cur->data);
        cur = cur->next;
    }
    return result;
}

bool sameCandidate(const Candidate& a, const Candidate& b) {
    return a.id == b.id && a.judul == b.judul && a.kategori == b.kategori &&
           a.tahunTerbit == b.tahunTerbit && a.eksemplar == b.eksemplar &&
           a.kondisiFisik == b.kondisiFisik && a.frekuensiPinjam == b.frekuensiPinjam &&
           a.trenPermintaan == b.trenPermintaan && a.tingkatKebutuhan == b.tingkatKebutuhan &&
           a.status == b.status && a.dataOrigin == b.dataOrigin && a.seed == b.seed;
}

int countNodes(Node* head) {
    int n = 0;
    Node* cur = head;
    while (cur != nullptr) { ++n; cur = cur->next; }
    return n;
}

void clearList(Node*& head) {
    while (head != nullptr) {
        Node* next = head->next;
        delete head;
        head = next;
    }
    head = nullptr;
}

static std::string escapeCsvField(const std::string& s) {
    if (s.find(',') == std::string::npos && s.find('"') == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) { if (c == '"') out += "\"\""; else out += c; }
    out += "\"";
    return out;
}

static bool hasLineBreak(const std::string& s) {
    return s.find('\n') != std::string::npos || s.find('\r') != std::string::npos;
}

static void appendPending(Node*& tail, const Candidate& c) {
    Node* n = new Node(c);
    if (tail != nullptr) tail->next = n;
    tail = n;
}

static void appendList(Node*& head, Node* other) {
    if (other == nullptr) return;
    if (head == nullptr) { head = other; return; }
    Node* cur = head;
    while (cur->next != nullptr) cur = cur->next;
    cur->next = other;
}

static void validateCandidate(Candidate& c) {
    c.alasanStatus.clear();
    // cek field wajib kosong
    if (isEmptyField(c.id) || isEmptyField(c.judul) || isEmptyField(c.kategori) ||
        c.dataOrigin.empty()) {
        c.status = Status::DATA_INCOMPLETE;
        c.alasanStatus = "field wajib kosong";
        return;
    }
    // kategori
    if (!isKnownCategory(c.kategori)) {
        c.status = Status::INVALID;
        c.alasanStatus = "kategori tidak dikenal";
        return;
    }
    // rentang
    if (c.tahunTerbit < 1900 || c.tahunTerbit > 2026) {
        c.status = Status::INVALID;
        c.alasanStatus = "tahun_terbit di luar rentang 1900-2026";
        return;
    }
    if (c.eksemplar < 0) {
        c.status = Status::INVALID;
        c.alasanStatus = "eksemplar negatif";
        return;
    }
    if (c.kondisiFisik < 0 || c.kondisiFisik > 4) {
        c.status = Status::INVALID;
        c.alasanStatus = "kondisi_fisik di luar 0-4";
        return;
    }
    if (c.frekuensiPinjam < 0) {
        c.status = Status::INVALID;
        c.alasanStatus = "frekuensi_pinjam negatif";
        return;
    }
    if (c.tingkatKebutuhan < 0 || c.tingkatKebutuhan > 4) {
        c.status = Status::INVALID;
        c.alasanStatus = "tingkat_kebutuhan di luar 0-4";
        return;
    }
    // tren boleh negatif tapi harus numerik (sudah diparse). tidak ada rentang keras selain numerik.
    c.status = Status::VALID;
    c.alasanStatus = "";
}

// Split CSV sederhana (tanpa quote kompleks di dataset kita). Mendukung quoted field dasar.
static std::vector<std::string> splitCsvLine(const std::string& line) {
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

bool parseCandidateLine(const std::string& line, int lineNo, Candidate& out, std::string& err) {
    (void)lineNo;
    std::vector<std::string> cols = splitCsvLine(line);
    // dukung 10 kolom (tanpa data_origin/seed) atau 12 kolom (dengan)
    if (cols.size() != 10 && cols.size() != 12) {
        err = "jumlah kolom tidak sesuai (diharapkan 10 atau 12, dapat " + std::to_string(cols.size()) + ")";
        return false;
    }
    Candidate c;
    c.id = trim(cols[0]);
    c.judul = trim(cols[1]);
    c.kategori = trim(cols[2]);

    // field wajib kosong (numerik/kategori) -> DATA_INCOMPLETE
    bool anyEmptyNumeric = isEmptyField(cols[3]) || isEmptyField(cols[4]) || isEmptyField(cols[5]) ||
                           isEmptyField(cols[6]) || isEmptyField(cols[7]) || isEmptyField(cols[8]);
    if (isEmptyField(c.id) || isEmptyField(c.judul) || isEmptyField(c.kategori) || anyEmptyNumeric) {
        // coba tetap isi apa yang bisa untuk pelaporan, lalu tandai DATA_INCOMPLETE
        c.tahunTerbit = 0; c.eksemplar = 0; c.kondisiFisik = 0; c.frekuensiPinjam = 0; c.trenPermintaan = 0.0; c.tingkatKebutuhan = 0;
        c.status = Status::DATA_INCOMPLETE;
        c.alasanStatus = "field wajib kosong/N/A";
        if (cols.size() == 12) { c.dataOrigin = trim(cols[10]); c.seed = 0; parseIntStrict(cols[11], c.seed); }
        // jika status kolom disediakan dan menyatakan DATA_INCOMPLETE/INVALID, hormati yang lebih spesifik
        std::string st = trim(cols[9]);
        if (!st.empty()) {
            Status fromFile = statusFromString(st);
            if (fromFile == Status::INVALID) { c.status = Status::INVALID; if (c.alasanStatus.empty()) c.alasanStatus = "invalid dari file"; }
            else if (fromFile == Status::DATA_INCOMPLETE) c.status = Status::DATA_INCOMPLETE;
        }
        out = c;
        return true; // baris tetap diparse sebagai record non-VALID (bukan crash), caller bisa catat
    }

    int tahun=0, eks=0, kondisi=0, freq=0, butuh=0;
    double tren=0.0;
    if (!parseIntStrict(cols[3], tahun)) { err = "tahun_terbit bukan integer"; return false; }
    if (!parseIntStrict(cols[4], eks)) { err = "eksemplar bukan integer"; return false; }
    if (!parseIntStrict(cols[5], kondisi)) { err = "kondisi_fisik bukan integer"; return false; }
    if (!parseIntStrict(cols[6], freq)) { err = "frekuensi_pinjam bukan integer"; return false; }
    if (!parseDoubleStrict(cols[7], tren)) { err = "tren_permintaan bukan angka"; return false; }
    if (!parseIntStrict(cols[8], butuh)) { err = "tingkat_kebutuhan bukan integer"; return false; }

    c.tahunTerbit = tahun;
    c.eksemplar = eks;
    c.kondisiFisik = kondisi;
    c.frekuensiPinjam = freq;
    c.trenPermintaan = tren;
    c.tingkatKebutuhan = butuh;
    c.status = statusFromString(trim(cols[9]));
    if (cols.size() == 12) {
        c.dataOrigin = trim(cols[10]);
        if (!parseIntStrict(cols[11], c.seed)) c.seed = 42;
    } else {
        c.dataOrigin = "SYNTHETIC";
        c.seed = 42;
    }

    // validasi ulang berdasarkan nilai (sumber kebenaran)
    Status parsedStatus = c.status;
    validateCandidate(c);
    // jika parser menandai VALID tapi nilai sebenarnya invalid/incomplete, validateCandidate sudah koreksi.
    // jika file menandai INVALID/DATA_INCOMPLETE tapi nilai valid, pertahankan penanda file.
    if (parsedStatus == Status::INVALID && c.status == Status::VALID) { c.status = Status::INVALID; c.alasanStatus = "ditandai INVALID pada file"; }
    if (parsedStatus == Status::DATA_INCOMPLETE && c.status == Status::VALID) { c.status = Status::DATA_INCOMPLETE; c.alasanStatus = "ditandai DATA_INCOMPLETE pada file"; }

    out = c;
    return true;
}

LoadReport loadCsv(const std::string& path, Node*& head, bool clearFirst) {
    LoadReport report;
    std::ifstream in(path);
    if (!in.is_open()) {
        report.messages += "ERROR: gagal membuka file: " + path + "\n";
        report.failed = 1;
        return report;
    }
    Node* pending = nullptr;
    Node* pendingTail = nullptr;
    std::string line;
    int lineNo = 0;
    bool headerSkipped = false;
    while (std::getline(in, line)) {
        lineNo++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        if (!headerSkipped) {
            if (line.find("id,") == 0 || line.find("id;") == 0) { headerSkipped = true; continue; }
            headerSkipped = true;
        }
        report.totalRows++;
        Candidate c;
        std::string err;
        if (!parseCandidateLine(line, lineNo, c, err)) {
            report.failed++;
            report.messages += "Baris " + std::to_string(lineNo) + ": GAGAL parse (" + err + ") - record di-skip\n";
            continue;
        }
        if (idExists(pending, c.id) || (!clearFirst && idExists(head, c.id))) {
            report.failed++;
            report.messages += "Baris " + std::to_string(lineNo) + ": GAGAL ID duplikat (" + c.id + ") - record di-skip\n";
            continue;
        }
        appendPending(pendingTail, c);
        if (pending == nullptr) pending = pendingTail;
        report.loaded++;
        if (c.status != Status::VALID) {
            report.messages += "Baris " + std::to_string(lineNo) + ": dimuat sebagai " + statusToString(c.status) + " (" + c.alasanStatus + ")\n";
        }
    }
    if (in.bad()) {
        report.messages += "ERROR: gagal membaca file: " + path + "\n";
        report.failed++;
        clearList(pending);
        return report;
    }
    if (pending == nullptr) {
        if (report.totalRows == 0) {
            report.messages += "ERROR: file kosong atau tanpa baris data: " + path + "\n";
            report.failed++;
        } else {
            report.messages += "ERROR: tidak ada baris yang dapat dimuat; data aktif tidak diubah\n";
        }
        return report;
    }
    if (clearFirst) {
        clearList(head);
        head = pending;
    } else {
        appendList(head, pending);
    }
    return report;
}

bool saveCsv(const std::string& path, Node* head, std::string& err) {
    std::string tmp = path + ".tmp";
    std::ofstream out(tmp, std::ios::trunc);
    if (!out.is_open()) { err = "gagal membuka file untuk tulis: " + tmp; return false; }
    out << "id,judul,kategori,tahun_terbit,eksemplar,kondisi_fisik,frekuensi_pinjam,tren_permintaan,tingkat_kebutuhan,status,data_origin,seed\n";
    Node* cur = head;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        if (hasLineBreak(c.id) || hasLineBreak(c.judul) || hasLineBreak(c.kategori) || hasLineBreak(c.dataOrigin)) {
            err = "field teks mengandung newline; tidak dapat ditulis sebagai satu baris CSV";
            out.close();
            std::remove(tmp.c_str());
            return false;
        }
        out << escapeCsvField(c.id) << ','
            << escapeCsvField(c.judul) << ','
            << escapeCsvField(c.kategori) << ','
            << c.tahunTerbit << ','
            << c.eksemplar << ','
            << c.kondisiFisik << ','
            << c.frekuensiPinjam << ','
            << std::setprecision(std::numeric_limits<double>::max_digits10) << c.trenPermintaan << ','
            << c.tingkatKebutuhan << ','
            << statusToString(c.status) << ','
            << escapeCsvField(c.dataOrigin) << ','
            << c.seed << '\n';
        cur = cur->next;
    }
    out.close();
    if (!out) {
        err = "gagal menulis file: " + tmp;
        std::remove(tmp.c_str());
        return false;
    }
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        err = "gagal mengganti file CSV: " + path;
        std::remove(tmp.c_str());
        return false;
    }
    return true;
}

static void printRow(const Candidate& c) {
    std::cout << std::left << std::setw(9) << c.id
              << std::setw(28) << (c.judul.size() > 26 ? c.judul.substr(0, 23) + "..." : c.judul)
              << std::setw(12) << c.kategori
              << std::setw(7) << c.tahunTerbit
              << std::setw(5) << c.eksemplar
              << std::setw(4) << c.kondisiFisik
              << std::setw(6) << c.frekuensiPinjam
              << std::setw(8) << std::fixed << std::setprecision(1) << c.trenPermintaan
              << std::setw(4) << c.tingkatKebutuhan
              << std::setw(16) << statusToString(c.status);
    if (!c.alasanStatus.empty()) std::cout << " (" << c.alasanStatus << ")";
    std::cout << '\n';
}

void displayList(Node* head) {
    if (head == nullptr) {
        std::cout << "(List kosong)\n";
        return;
    }
    std::cout << std::left << std::setw(9) << "ID" << std::setw(28) << "Judul" << std::setw(12) << "Kategori"
              << std::setw(7) << "Tahun" << std::setw(5) << "Eks" << std::setw(4) << "Knd" << std::setw(6) << "Freq"
              << std::setw(8) << "Tren%" << std::setw(4) << "But" << std::setw(16) << "Status" << '\n';
    std::cout << std::string(110, '-') << '\n';
    Node* cur = head;
    int n = 0;
    while (cur != nullptr) {
        printRow(cur->data);
        cur = cur->next;
        n++;
    }
    std::cout << "Total node: " << n << '\n';
}
