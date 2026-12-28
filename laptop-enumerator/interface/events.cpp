// classclose: close ONE class from a set of entry positions and return every position that leaves it.
//
//   classclose [--exits FILE] [--check] [--support BUDGET] < entries
//
// Positions are text, one per line, as spider4-strict-v1:  "hidden|faceup/... <stock or -> <suits of removed runs or ->",
// bottom card first. All entries must be of the same class. No deal is needed.
// Default: unpruned. Every legal move of every reached position is followed; exits are exact and without repeats.
// --check     also close the class with a plain hash set of full positions and stop if anything differs (small classes).
// --support B (only if built with -DWITH_SUPPORT) drop entries and exits that the desktop project's support rule proves lost
//             within B abstract states. The verdict "is there a win" is preserved if the rule is sound; the counts are NOT
//             an enumeration, and the output says so.
// After the last stock row, columns without face-down cards are interchangeable; positions are reported in one column order.
#include "../src/codec.h"
#include "../src/pagestore.h"
#include <chrono>
#include <iostream>
#include <set>
#include <sstream>
#include <unordered_set>
#ifdef WITH_SUPPORT
#include "spider/support.hpp"
#endif

static const char *RANKS = "A23456789TJQK", *SUITS = "CDHS";
static int readCard(const std::string &s, size_t at) {
    const char *r = strchr(RANKS, s[at]), *u = strchr(SUITS, s[at + 1]);
    if (!r || !u) FATAL(2, "bad card %.2s", s.c_str() + at);
    return 1 + (int)(u - SUITS) * 13 + (int)(r - RANKS);
}
// text -> State; fills stockCards with what is still to be dealt
static void parse(const std::string &line, State &q, std::vector<int> &stockCards) {
    std::istringstream in(line); std::string table, stock, done, col;
    if (!(in >> table >> stock >> done)) FATAL(2, "a position needs three fields");
    std::istringstream cols(table + "/"); int i = 0, count[53] = {0};
    for (; std::getline(cols, col, '/'); i++) {
        const size_t bar = col.find('|'); if (i >= 10 || bar == std::string::npos || bar % 2 || (col.size() - bar - 1) % 2) FATAL(2, "bad column");
        int n = 0;
        for (size_t at = 0; at < col.size(); at += 2) { if (at == bar) at++; if (at >= col.size()) break; const int c = readCard(col, at); q.c[i][n++] = (u8)c; count[c]++; }
        q.n[i] = (u8)n; q.down[i] = (u8)(bar / 2);
        if (q.down[i] > 5 || q.down[i] > n || (n && q.down[i] == n)) FATAL(2, "bad face-down count");
    }
    if (i != 10) FATAL(2, "ten columns needed");
    stockCards.clear();
    if (stock != "-") for (size_t at = 0; at + 1 < stock.size(); at += 2) { stockCards.push_back(readCard(stock, at)); count[stockCards.back()]++; }
    if (stockCards.size() % 10 || stockCards.size() > 50) FATAL(2, "stock must be whole rows of ten");
    q.stage = (u8)(5 - stockCards.size() / 10);
    memset(q.removed, 0, 4);
    if (done != "-") for (char ch : done) { const char *u = strchr(SUITS, ch); if (!u) FATAL(2, "bad suit"); q.removed[u - SUITS]++; }
    for (int c = 1; c <= 52; c++) if (count[c] + q.removed[suitOf(c)] != 2) FATAL(2, "not two full decks");
}
static std::string cardText(int c) { return {RANKS[rankOf(c)], SUITS[suitOf(c)]}; }
static std::string text(const State &q) {
    std::string s;
    for (int i = 0; i < 10; i++) {
        if (i) s += '/';
        for (int j = 0; j <= q.n[i]; j++) { if (j == q.down[i]) s += '|'; if (j < q.n[i]) s += cardText(q.c[i][j]); }
    }
    s += ' ';
    if (q.stage == 5) s += '-';
    for (int r = q.stage; r < 5; r++) for (int i = 0; i < 10; i++) s += cardText(stockRow[r][i]);
    s += ' ';
    std::string done; for (int u = 0; u < 4; u++) done += std::string(q.removed[u], SUITS[u]);
    return s + (done.empty() ? "-" : done);
}
static std::string record(const State &q) { u8 b[MAXREC + 8]; const int l = pack(q, b); return std::string((const char *)b, l); }

// f(successor, isDeal) for every legal move
template <class F> static void successors(const State &p, F f) {
    State q;
    auto copy = [&]() { q.stage = p.stage; memcpy(q.removed, p.removed, 4); memcpy(q.n, p.n, 10); memcpy(q.down, p.down, 10); for (int i = 0; i < 10; i++) memcpy(q.c[i], p.c[i], p.n[i]); };
    bool empty = false; for (int i = 0; i < 10; i++) if (!p.n[i]) empty = true;
    if (p.stage < 5 && !empty) { copy(); q.stage++; for (int i = 0; i < 10; i++) q.c[i][q.n[i]++] = stockRow[p.stage][i]; for (int i = 0; i < 10; i++) settle(q, i); f(q, true); }
    for (int a = 0; a < 10; a++) for (int len = 1; len <= p.n[a] - p.down[a]; len++) {
        const int h = p.c[a][p.n[a] - len];
        if (len > 1 && (rankOf(h) == 0 || p.c[a][p.n[a] - len + 1] != h - 1)) break;
        for (int t = 0; t < 10; t++) {
            if (t == a || (p.n[t] && rankOf(p.c[t][p.n[t] - 1]) != rankOf(h) + 1)) continue;
            copy(); memcpy(q.c[t] + q.n[t], q.c[a] + q.n[a] - len, len); q.n[t] += len; q.n[a] -= len; settle(q, a); settle(q, t); f(q, false);
        }
    }
}

// events: unpruned search of everything reachable from the positions on stdin, each on its own, looking for a turned card,
// a finished run or an empty column (built from classclose.cpp)
int main() {
    std::string line; static State q, a; std::vector<int> stock; u64 done = 0, capped = 0, positions = 0, events = 0;
    while (std::getline(std::cin, line)) {
        parse(line, q, stock); if (!stock.empty()) FATAL(2, "last stage only"); for (int i = 0; i < 10; i++) { origDown[i] = q.down[i]; memcpy(orig[i], q.c[i], q.down[i]); }
        std::unordered_set<std::string> seen{record(q)}; std::vector<std::string> todo{record(q)}; bool event = false, over = false;
        while (!todo.empty() && !event && !over) {
            const std::string r = todo.back(); todo.pop_back(); unpack((const u8 *)r.data(), a);
            for (int i = 0; i < 10; i++) if (!a.n[i]) event = true;
            const u64 layer = keyOf(a);
            successors(a, [&](const State &s, bool) { if (keyOf(s) != layer) event = true; const std::string t = record(s); if (seen.insert(t).second) todo.push_back(t); });
            over = seen.size() > 3000000;
        }
        done++; positions += seen.size(); events += event; capped += over && !event;
    }
    printf("starts %llu, positions visited %llu, starts from which an event was found %llu, stopped at the size limit %llu\n", (unsigned long long)done, (unsigned long long)positions, (unsigned long long)events, (unsigned long long)capped);
}
