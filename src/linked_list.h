#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "model.h"
#include <string>

struct LoadReport {
    int totalRows = 0;
    int loaded = 0;
    int failed = 0;
    std::string messages; // ringkas
};

Node* insertBack(Node*& head, const Candidate& c);
Node* insertFront(Node*& head, const Candidate& c);
Node* findById(Node* head, const std::string& id);
Node* findByIdConst(Node* head, const std::string& id);
bool idExists(Node* head, const std::string& id);
bool updateById(Node* head, const std::string& id, const Candidate& updated);
bool deleteById(Node*& head, const std::string& id, Candidate* deletedOut = nullptr);
int countNodes(Node* head);
void displayList(Node* head);
void clearList(Node*& head);
Node* copyList(Node* head);
bool sameCandidate(const Candidate& a, const Candidate& b);

// CSV
bool parseCandidateLine(const std::string& line, int lineNo, Candidate& out, std::string& err);
LoadReport loadCsv(const std::string& path, Node*& head, bool clearFirst = true);
bool saveCsv(const std::string& path, Node* head, std::string& err);

#endif
