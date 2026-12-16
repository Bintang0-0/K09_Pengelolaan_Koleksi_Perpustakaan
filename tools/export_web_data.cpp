#include "../src/linked_list.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

static std::string jsonEscape(const std::string& s) {
    std::ostringstream out;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"') out << "\\\"";
        else if (c == '\\') out << "\\\\";
        else if (c == '\n') out << "\\n";
        else if (c == '\r') out << "\\r";
        else if (c == '\t') out << "\\t";
        else out << c;
    }
    return out.str();
}

int main(int argc, char* argv[]) {
    std::string csv = "data/dataset_synthetic.csv";
    std::string outPath = "web/data.js";
    if (argc >= 2) outPath = argv[1];
    if (argc >= 3) csv = argv[2];

    Node* head = nullptr;
    LoadReport rep = loadCsv(csv, head, true);
    if (rep.loaded != 30 || rep.failed != 0) {
        std::cerr << "Gagal menyiapkan data web: loaded=" << rep.loaded << " failed=" << rep.failed << "\n";
        clearList(head);
        return 1;
    }

    std::ofstream out(outPath, std::ios::trunc);
    if (!out.is_open()) {
        std::cerr << "Gagal membuka output: " << outPath << "\n";
        clearList(head);
        return 1;
    }
    out << "const K09_DATA = [\n";
    Node* cur = head;
    int n = 0;
    while (cur != nullptr) {
        const Candidate& c = cur->data;
        out << "  {id:\"" << jsonEscape(c.id) << "\",judul:\"" << jsonEscape(c.judul)
            << "\",kategori:\"" << jsonEscape(c.kategori) << "\",tahunTerbit:" << c.tahunTerbit
            << ",eksemplar:" << c.eksemplar << ",kondisiFisik:" << c.kondisiFisik
            << ",frekuensiPinjam:" << c.frekuensiPinjam
            << ",trenPermintaan:" << std::setprecision(10) << c.trenPermintaan
            << ",tingkatKebutuhan:" << c.tingkatKebutuhan
            << ",status:\"" << statusToString(c.status) << "\""
            << ",dataOrigin:\"" << jsonEscape(c.dataOrigin) << "\",seed:" << c.seed << "}";
        if (cur->next != nullptr) out << ',';
        out << '\n';
        cur = cur->next;
        n++;
    }
    out << "];\n";
    out << "if (typeof module !== 'undefined' && module.exports) module.exports = K09_DATA;\n";
    out.close();
    clearList(head);
    std::cout << "OK: wrote " << n << " records to " << outPath << "\n";
    return out ? 0 : 1;
}
