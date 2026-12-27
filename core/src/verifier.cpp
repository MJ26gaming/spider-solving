#include "spider/verifier.hpp"
#include <string>
// Representation differs from the engines on purpose: each physical card is an object linked to
// the card it lies on, and a sequence is validated by following links down from the column top.
namespace spider {
namespace {
struct Node { int value = 0; char suit = 0; int below = -1; bool up = false; };
int valueOf(char c) {
    switch (c) {
        case 'A': return 1; case 'T': return 10; case 'J': return 11; case 'Q': return 12; case 'K': return 13;
        default: return c >= '2' && c <= '9' ? c - '0' : 0;
    }
}
struct Table {
    Node node[104];
    int top[10];
    int nextStock = 54, removed = 0;
    void put(int col, int id, bool up) { node[id].below = top[col]; node[id].up = up; top[col] = id; }
    // Card that is `n-1` links beneath the top, provided those links form a suited descending chain.
    int chainBase(int col, int n) const {
        int id = top[col];
        if (id < 0 || !node[id].up) return -1;
        while (--n > 0) {
            int b = node[id].below;
            if (b < 0 || !node[b].up || node[b].suit != node[id].suit || node[b].value != node[id].value + 1) return -1;
            id = b;
        }
        return id;
    }
    void tidy(int col) {
        if (top[col] >= 0 && node[top[col]].value == 1) {
            int k = chainBase(col, 13);
            if (k >= 0) { top[col] = node[k].below; ++removed; }
        }
        if (top[col] >= 0) node[top[col]].up = true;
    }
};
}  // namespace
Verdict verifySolution(std::string_view deck, std::string_view sol) {
    Verdict v;
    auto fail = [&](const std::string& e) { v.ok = false; v.error = "move " + std::to_string(v.moves) + ": " + e; return v; };
    if (deck.size() != 208) return fail("deck length");
    Table t;
    int copies[14][128] = {};
    for (int i = 0; i < 104; ++i) {
        t.node[i].value = valueOf(deck[2 * i]);
        t.node[i].suit = deck[2 * i + 1];
        char s = t.node[i].suit;
        if (!t.node[i].value || (s != 'C' && s != 'D' && s != 'H' && s != 'S')) return fail("bad card");
        if (++copies[t.node[i].value][int(s)] > 2) return fail("not two standard decks");
    }
    for (int& x : t.top) x = -1;
    for (int i = 0; i < 54; ++i) t.put(i % 10, i, i >= 44);
    size_t i = 0;
    while (i < sol.size()) {
        if (sol[i] == ' ') { ++i; continue; }
        size_t e = sol.find(' ', i);
        if (e == std::string_view::npos) e = sol.size();
        auto tok = sol.substr(i, e - i);
        i = e;
        ++v.moves;
        if (t.removed == 8) return fail("move after win");
        if (tok == "D") {
            if (t.nextStock >= 104) return fail("stock exhausted");
            for (int x : t.top) if (x < 0) return fail("deal with empty column");
            for (int c = 0; c < 10; ++c) t.put(c, t.nextStock++, true);
            for (int c = 0; c < 10; ++c) t.tidy(c);
            continue;
        }
        if (tok.size() != 3) return fail("bad token");
        int f = tok[0] - '0', d = tok[1] - '0', n = tok[2] >= 'a' ? tok[2] - 'a' + 10 : tok[2] - '0';
        if (f < 0 || f > 9 || d < 0 || d > 9 || f == d || n < 1 || n > 13) return fail("bad token");
        int base = t.chainBase(f, n);
        if (base < 0) return fail("cards do not form a movable suited run");
        if (t.top[d] >= 0 && t.node[t.top[d]].value != t.node[base].value + 1) return fail("destination rank");
        int newFrom = t.node[base].below;
        t.node[base].below = t.top[d];
        t.top[d] = t.top[f];
        t.top[f] = newFrom;
        t.tidy(f);
        t.tidy(d);
    }
    v.completed = t.removed;
    if (t.removed != 8) return fail("only " + std::to_string(t.removed) + " sequences completed");
    for (int x : t.top) if (x >= 0) return fail("tableau not empty");
    v.ok = true;
    return v;
}
}  // namespace spider
