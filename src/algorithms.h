#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "model.h"
#include <string>
#include <vector>

struct ScoreContext {
    int minTahun = 0;
    int maxTahun = 0;
    int minEksemplar = 0;
    int maxEksemplar = 0;
    int minFrekuensi = 0;
    int maxFrekuensi = 0;
    double minTren = 0.0;
    double maxTren = 0.0;
    int validCount = 0;
};

double scoreBenefit(double x, double min, double max);
double scoreCost(double x, double min, double max);
double scoreLevel(int level);
double scoreKategori(const std::string& kategori);

ScoreContext buildScoreContext(Node* head);
double hitungM1(const Candidate& c, const ScoreContext& ctx);
double hitungM2(const Candidate& c, const ScoreContext& ctx);
double hitungS(Candidate& c, const ScoreContext& ctx);
int hitungSemuaSkor(Node* head);

bool rankingLebihBaik(const Candidate& a, const Candidate& b);
void selectionSortRanking(std::vector<Candidate>& data);
std::vector<Candidate> buildRanking(Node* head);

Node* linearSearchById(Node* head, const std::string& id);
std::vector<Node*> linearSearchByKategori(Node* head, const std::string& kategori);
std::vector<Node*> linearSearchByJudul(Node* head, const std::string& keyword);

void showRanking(Node* head, int limit = 10);
void showSkorKomponen(Node* head, int limit = 10);
void showExcluded(Node* head);

#endif
