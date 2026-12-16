#ifndef STACK_H
#define STACK_H

#include "model.h"
#include <string>

enum class ActionType { ADD, UPDATE, DELETE_REC };

struct Action {
    ActionType type = ActionType::ADD;
    Candidate before;
    Candidate after;
    bool hasBefore = false;
    bool hasAfter = false;
};

struct UndoStack {
    static const int MAX = 100;
    Action items[MAX];
    int top = -1;
};

void stackInit(UndoStack& s);
bool stackIsEmpty(const UndoStack& s);
bool stackIsFull(const UndoStack& s);
bool stackPush(UndoStack& s, const Action& a);
bool stackPop(UndoStack& s, Action& out);
bool stackPeek(const UndoStack& s, Action& out);
int stackSize(const UndoStack& s);
void stackClear(UndoStack& s);
std::string actionToString(const Action& a);
bool undoLastAction(Node*& head, UndoStack& s, std::string& message);

#endif
