#include "../src/algorithms.h"
#include "../src/linked_list.h"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static std::string f2(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << v;
    return oss.str();
}

static bool emptyField(const std::string& s) {
    return s.empty() || s == "N/A" || s == "NA" || s == "-" || s == "null";
}

static Candidate classify(Candidate c) {
    if (emptyField(c.id) || emptyField(c.judul) || emptyField(c.kategori)) {
        c.status = Status::DATA_INCOMPLETE;
        c.alasanStatus = "field wajib kosong/N/A";
        return c;
    }
    const std::string known[] = {"Buku teks", "Referensi", "Fiksi", "Majalah", "Lainnya"};
    bool dikenal = false;
    for (int i = 0; i < 5; ++i) if (c.kategori == known[i]) dikenal = true;
    if (!dikenal) {
        c.status = Status::INVALID;
        c.alasanStatus = "kategori tidak dikenal";
        return c;
    }
    c.status = Status::VALID;
    c.alasanStatus.clear();
    return c;
}

static Candidate fixture(const std::string& id, const std::string& judul, const std::string& kategori) {
    Candidate c;
    c.id = id;
    c.judul = judul;
    c.kategori = kategori;
    c.tahunTerbit = 2020;
    c.eksemplar = 2;
    c.kondisiFisik = 2;
    c.frekuensiPinjam = 5;
    c.trenPermintaan = 1.0;
    c.tingkatKebutuhan = 2;
    c.dataOrigin = "SYNTHETIC";
    c.seed = 42;
    return classify(c);
}

static std::string joinIds(const std::vector<std::string>& ids) {
    std::string out;
    for (size_t i = 0; i < ids.size(); ++i) {
        if (i != 0) out += ',';
        out += ids[i];
    }
    return out;
}

static void printVector(const std::string& name, const Candidate& c) {
    std::cout << "vector;" << name << ';' << c.id << ';' << statusToString(c.status)
              << ";m1=" << f2(c.m1) << ";m2=" << f2(c.m2) << ";s=" << f2(c.s)
              << ";alasan=" << (c.alasanStatus.empty() ? "-" : c.alasanStatus) << '\n';
}

int main() {
    Node* head = nullptr;
    LoadReport rep = loadCsv("data/dataset_synthetic.csv", head, true);
    if (rep.loaded != 30 || rep.failed != 0) {
        std::cerr << "Gagal memuat dataset untuk test vector\n";
        clearList(head);
        return 1;
    }
    hitungSemuaSkor(head);
    std::vector<Candidate> ranking = buildRanking(head);

    Node* a = findById(head, "K09-002");
    Node* b = findById(head, "K09-001");
    Node* c = findById(head, "K09-018");
    printVector("V1", a->data);
    printVector("V2", b->data);
    printVector("V3", c->data);
    printVector("V4", fixture("X1", "Judul Invalid", "Komik"));
    printVector("V5", fixture("I1", "", "Fiksi"));

    std::vector<std::string> top5;
    for (size_t i = 0; i < ranking.size() && i < 5; ++i) top5.push_back(ranking[i].id);
    std::cout << "ranking;" << joinIds(top5) << '\n';

    std::vector<std::string> byId;
    Node* hit = linearSearchById(head, "K09-015");
    if (hit != nullptr) byId.push_back(hit->data.id);
    std::cout << "search;id;K09-015;count=" << byId.size() << ";ids=" << joinIds(byId) << '\n';

    std::vector<Node*> byKat = linearSearchByKategori(head, "Referensi");
    std::vector<std::string> idsKat;
    for (size_t i = 0; i < byKat.size(); ++i) idsKat.push_back(byKat[i]->data.id);
    std::cout << "search;kategori;Referensi;count=" << idsKat.size() << ";ids=" << joinIds(idsKat) << '\n';

    std::vector<Node*> byJudul = linearSearchByJudul(head, "Ensiklopedia");
    std::vector<std::string> idsJudul;
    for (size_t i = 0; i < byJudul.size(); ++i) idsJudul.push_back(byJudul[i]->data.id);
    std::cout << "search;judul;Ensiklopedia;count=" << idsJudul.size() << ";ids=" << joinIds(idsJudul) << '\n';

    clearList(head);
    return 0;
}
