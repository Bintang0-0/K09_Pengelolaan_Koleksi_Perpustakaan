#include "stack.h"

void stackInit(UndoStack& s) { s.top = -1; }

bool stackIsEmpty(const UndoStack& s) { return s.top < 0; }

bool stackIsFull(const UndoStack& s) { return s.top >= UndoStack::MAX - 1; }

bool stackPush(UndoStack& s, const Action& a) {
    if (stackIsFull(s)) return false;
    s.top++;
    s.items[s.top] = a;
    return true;
}

bool stackPop(UndoStack& s, Action& out) {
    if (stackIsEmpty(s)) return false;
    out = s.items[s.top];
    s.top--;
    return true;
}

bool stackPeek(const UndoStack& s, Action& out) {
    if (stackIsEmpty(s)) return false;
    out = s.items[s.top];
    return true;
}

int stackSize(const UndoStack& s) { return s.top + 1; }

void stackClear(UndoStack& s) { s.top = -1; }

std::string actionToString(const Action& a) {
    std::string t;
    switch (a.type) {
        case ActionType::ADD: t = "ADD"; break;
        case ActionType::UPDATE: t = "UPDATE"; break;
        case ActionType::DELETE_REC: t = "DELETE"; break;
    }
    std::string id = a.hasAfter ? a.after.id : (a.hasBefore ? a.before.id : "?");
    return t + "(" + id + ")";
}
