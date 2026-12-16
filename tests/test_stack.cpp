#include "../src/stack.h"
#include "../src/linked_list.h"
#include <iostream>

static int passed = 0, failed = 0;
#define T(name, cond) do { if (cond) { std::cout << "[PASS] " << name << "\n"; ++passed; } else { std::cout << "[FAIL] " << name << "\n"; ++failed; } } while(0)

static Candidate makeC(const std::string& id, const std::string& judul = "Judul") {
    Candidate c;
    c.id = id; c.judul = judul; c.kategori = "Fiksi"; c.tahunTerbit = 2020;
    c.eksemplar = 2; c.kondisiFisik = 2; c.frekuensiPinjam = 5; c.trenPermintaan = 1.5;
    c.tingkatKebutuhan = 2; c.status = Status::VALID; c.dataOrigin = "SYNTHETIC"; c.seed = 42;
    return c;
}

static Action makeAction(ActionType t, const Candidate& c) {
    Action a;
    a.type = t;
    if (t == ActionType::ADD) { a.after = c; a.hasAfter = true; }
    else { a.before = c; a.hasBefore = true; }
    return a;
}

int main() {
    std::cout << "=== Test Stack LIFO Manual & Undo (K09) ===\n";

    UndoStack s;
    stackInit(s);
    T("init: empty", stackIsEmpty(s));
    T("init: not full", !stackIsFull(s));
    T("init: size 0", stackSize(s) == 0);
    Action out;
    T("empty: peek false", !stackPeek(s, out));
    T("empty: pop false", !stackPop(s, out));

    stackPush(s, makeAction(ActionType::ADD, makeC("A")));
    stackPush(s, makeAction(ActionType::UPDATE, makeC("B")));
    stackPush(s, makeAction(ActionType::DELETE_REC, makeC("C")));
    T("push: size 3", stackSize(s) == 3);
    T("push: not empty", !stackIsEmpty(s));
    T("peek: teratas C", stackPeek(s, out) && out.before.id == "C");
    T("pop: urutan C,B,A", stackPop(s, out) && actionToString(out) == "DELETE(C)" &&
      stackPop(s, out) && actionToString(out) == "UPDATE(B)" &&
      stackPop(s, out) && actionToString(out) == "ADD(A)");
    T("pop: kembali empty", stackIsEmpty(s) && stackSize(s) == 0);

    for (int i = 0; i < UndoStack::MAX; ++i) T(("push capacity " + std::to_string(i)).c_str(), stackPush(s, makeAction(ActionType::ADD, makeC("X"))));
    T("overflow: ditolak", !stackPush(s, makeAction(ActionType::ADD, makeC("Y"))));
    T("overflow: size tetap MAX", stackSize(s) == UndoStack::MAX);
    T("overflow: isFull true", stackIsFull(s));
    stackClear(s);
    T("clear: empty", stackIsEmpty(s) && stackSize(s) == 0 && !stackIsFull(s));

    T("actionToString ADD", actionToString(makeAction(ActionType::ADD, makeC("Q"))) == "ADD(Q)");
    T("actionToString UPDATE", actionToString(makeAction(ActionType::UPDATE, makeC("Q"))) == "UPDATE(Q)");
    T("actionToString DELETE", actionToString(makeAction(ActionType::DELETE_REC, makeC("Q"))) == "DELETE(Q)");

    Node* head = nullptr;
    insertBack(head, makeC("K09-A", "Awal A"));
    insertBack(head, makeC("K09-B", "Awal B"));

    Candidate oldB = findById(head, "K09-B")->data;
    Candidate newB = oldB;
    newB.judul = "Ubah B";
    newB.kategori = "Referensi";
    stackPush(s, makeAction(ActionType::UPDATE, oldB));
    updateById(head, "K09-B", newB);
    std::string msg;
    T("undo update: sukses", undoLastAction(head, s, msg));
    T("undo update: data lama kembali", findById(head, "K09-B")->data.judul == "Awal B");
    T("undo update: pesan", msg.find("Undo berhasil") != std::string::npos);

    Candidate deletedA;
    deleteById(head, "K09-A", &deletedA);
    stackPush(s, makeAction(ActionType::DELETE_REC, deletedA));
    T("undo delete: sukses", undoLastAction(head, s, msg));
    T("undo delete: record kembali", findById(head, "K09-A") != nullptr && countNodes(head) == 2);

    Candidate c = makeC("K09-C", "Baru C");
    stackPush(s, makeAction(ActionType::ADD, c));
    insertBack(head, c);
    T("undo add: sukses", undoLastAction(head, s, msg));
    T("undo add: record hilang", findById(head, "K09-C") == nullptr && countNodes(head) == 2);

    Candidate c2 = makeC("K09-D", "Baru D");
    stackPush(s, makeAction(ActionType::ADD, c2));
    stackPush(s, makeAction(ActionType::DELETE_REC, deletedA));
    deleteById(head, "K09-A", &deletedA);
    insertBack(head, c2);
    T("LIFO nyata: undo restore A sebelum hapus D", undoLastAction(head, s, msg));
    T("LIFO nyata: A ada", findById(head, "K09-A") != nullptr);
    T("LIFO nyata: D masih ada", findById(head, "K09-D") != nullptr && countNodes(head) == 3);
    T("LIFO nyata: undo berikutnya hapus D", undoLastAction(head, s, msg));
    T("LIFO nyata: D hilang", findById(head, "K09-D") == nullptr && countNodes(head) == 2);
    T("undo kosong: gagal aman", !undoLastAction(head, s, msg));
    T("undo kosong: pesan", msg.find("Riwayat kosong") != std::string::npos);

    clearList(head);
    std::cout << "=== RESULT: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
