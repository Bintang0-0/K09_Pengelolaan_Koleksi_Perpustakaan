#ifndef VALIDATION_H
#define VALIDATION_H

#include <map>
#include <string>
#include <vector>

struct ColumnStats {
    std::string name;
    int count = 0;
    double min = 0.0;
    double max = 0.0;
    double mean = 0.0;
    double median = 0.0;
    double q1 = 0.0;
    double q3 = 0.0;
    int outliers = 0;
    std::string outlierIds;
};

struct CategoryFreq {
    std::string kategori;
    int count = 0;
};

struct SensitivityScenario {
    std::string name;
    std::string weights;
    std::vector<std::string> top5;
    int top5Diff = 0;
    int maxRankShift = 0;
    double meanS = 0.0;
};

struct ValidationReport {
    bool headerOk = false;
    int dataRows = 0;
    int uniqueIds = 0;
    int duplicateIds = 0;
    int badTypes = 0;
    int badRanges = 0;
    int badCategories = 0;
    int badStatus = 0;
    int badOriginSeed = 0;
    int badDerived = 0;
    int zeroDenominators = 0;
    int normalizationMismatch = 0;
    bool allValid = false;
    std::vector<std::string> issues;
    std::vector<ColumnStats> stats;
    std::vector<CategoryFreq> kategoriFreq;
    std::map<std::string, int> statusFreq;
    std::vector<std::string> baselineTop5;
    std::vector<SensitivityScenario> scenarios;
    std::vector<std::string> relationNotes;
};

bool validateDataset(const std::string& path, ValidationReport& report);

#endif
