#include "stack.h"
#include "linked_list.h"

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

bool undoLastAction(Node*& head, UndoStack& s, std::string& message) {
    Action a;
    if (!stackPop(s, a)) {
        message = "Riwayat kosong. Tidak ada aksi untuk di-undo.";
        return false;
    }
    bool ok = false;
    if (a.type == ActionType::ADD && a.hasAfter) {
        ok = deleteById(head, a.after.id);
    } else if (a.type == ActionType::UPDATE && a.hasBefore) {
        ok = updateById(head, a.before.id, a.before);
    } else if (a.type == ActionType::DELETE_REC && a.hasBefore) {
        insertBack(head, a.before);
        ok = true;
    }
    if (!ok) {
        stackPush(s, a);
        message = "Undo gagal untuk " + actionToString(a) + "; aksi dikembalikan ke riwayat.";
        return false;
    }
    message = "Undo berhasil: " + actionToString(a);
    return true;
}
