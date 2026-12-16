#ifndef MODEL_H
#define MODEL_H

#include <string>

enum class Status { VALID, DATA_INCOMPLETE, INVALID };

inline std::string statusToString(Status s) {
    switch (s) {
        case Status::VALID: return "VALID";
        case Status::DATA_INCOMPLETE: return "DATA_INCOMPLETE";
        case Status::INVALID: return "INVALID";
    }
    return "INVALID";
}

inline Status statusFromString(const std::string& s) {
    if (s == "VALID") return Status::VALID;
    if (s == "DATA_INCOMPLETE") return Status::DATA_INCOMPLETE;
    if (s == "INVALID") return Status::INVALID;
    return Status::INVALID;
}

struct Candidate {
    std::string id;
    std::string judul;
    // M1
    std::string kategori;
    int tahunTerbit = 0;
    int eksemplar = 0;
    int kondisiFisik = 0; // 0-4
    // M2
    int frekuensiPinjam = 0;
    double trenPermintaan = 0.0;
    int tingkatKebutuhan = 0; // 0-4
    // hasil
    Status status = Status::VALID;
    std::string alasanStatus;
    std::string dataOrigin = "SYNTHETIC";
    int seed = 42;
    // skor (diisi tahap selanjutnya)
    double skorKategori = 0.0;
    double skorKebaruan = 0.0;
    double skorKelangkaan = 0.0;
    double skorKondisi = 0.0;
    double skorFrekuensi = 0.0;
    double skorTren = 0.0;
    double skorKebutuhan = 0.0;
    double m1 = 0.0;
    double m2 = 0.0;
    double s = 0.0;
};

struct Node {
    Candidate data;
    Node* next;
    explicit Node(const Candidate& c) : data(c), next(nullptr) {}
};

#endif
