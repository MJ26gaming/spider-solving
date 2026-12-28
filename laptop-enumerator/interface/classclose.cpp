// classclose: close ONE class from a set of entry positions and return every position that leaves it.
//
//   classclose [--exits FILE] [--check] [--support BUDGET [--mode entry|exit|both]] < entries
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

static u64 supportBudget = 0, tested = 0, condemned = 0, overBudget = 0, eventOpen = 0;
static double supportSeconds = 0;
static bool lost(const State &q, bool measure = true) {
#ifdef WITH_SUPPORT
    if (!supportBudget) return false;
    spider::Card col[10][105], stk[50]; const spider::Card *cp[10]; int len[10]; std::uint8_t hidden[10];
    auto card = [](int c) { return spider::makeCard(suitOf(c), rankOf(c) + 1); };
    for (int i = 0; i < 10; i++) { for (int j = 0; j < q.n[i]; j++) col[i][j] = card(q.c[i][j]); cp[i] = col[i]; len[i] = q.n[i]; hidden[i] = q.down[i]; }
    const int rows = 5 - q.stage; for (int r = 0; r < rows; r++) for (int i = 0; i < 10; i++) stk[r * 10 + i] = card(stockRow[q.stage + r][i]);
    const auto t0 = std::chrono::steady_clock::now();
    const auto res = spider::supportProof<10, 13>(cp, len, stk, rows, supportBudget, hidden);
    if (!measure) return res.lost && !res.limit;
    supportSeconds += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    tested++; condemned += res.lost; overBudget += res.limit; eventOpen += res.lost && res.event;
    return res.lost && !res.limit;
#else
    (void)q; return false;
#endif
}

struct Exit { std::unique_ptr<Codec> codec; u8 down[10], removed[4]; ps::Set set, retained; u64 n = 0; };

int main(int argc, char **argv) {
    std::string mode;
    std::string exitsPath; bool check = false;
    for (int i = 1; i < argc; i++) {
        const std::string a = argv[i];
        if (a == "--exits" && i + 1 < argc) exitsPath = argv[++i];
        else if (a == "--mode" && i + 1 < argc) mode = argv[++i];
        else if (a == "--check") check = true;
        else if (a == "--support" && i + 1 < argc) supportBudget = strtoull(argv[++i], 0, 10);
        else FATAL(2, "usage: classclose [--exits FILE] [--check] [--support BUDGET [--mode entry|exit|both]] < entries");
    }
    if (!mode.empty() && (!supportBudget || (mode != "entry" && mode != "exit" && mode != "both")))
        FATAL(2, "mode requires positive budget and entry, exit or both");
    if (mode.empty()) mode = supportBudget ? "both" : "none";
    const bool filterIn = supportBudget && mode != "exit", filterOut = supportBudget && mode != "entry";
    const bool saveRetained = filterOut && (check || !exitsPath.empty());
#ifndef WITH_SUPPORT
    if (supportBudget) FATAL(2, "built without -DWITH_SUPPORT");
#endif
    std::string line, key; std::vector<State> entries; std::vector<int> stockCards, firstStock; u64 given = 0;
    static State q;
    while (std::getline(std::cin, line)) {
        if (line.empty() || line[0] == '#') continue;
        parse(line, q, stockCards); given++;
        for (int r = q.stage; r < 5; r++) for (int i = 0; i < 10; i++) stockRow[r][i] = (u8)stockCards[(r - q.stage) * 10 + i];
        if (key.empty()) { key = classKey(q); firstStock = stockCards; for (int i = 0; i < 10; i++) { origDown[i] = q.down[i]; memcpy(orig[i], q.c[i], q.down[i]); } }
        else {
            if (classKey(q) != key || stockCards != firstStock) FATAL(2, "entry %llu is of another class", (unsigned long long)given);
            for (int i = 0; i < 10; i++) if (memcmp(orig[i], q.c[i], q.down[i])) FATAL(2, "entry %llu has other face-down cards", (unsigned long long)given);
        }
        entries.push_back(q);
    }
    if (entries.empty()) FATAL(2, "no entries");
    Codec codec(entries[0]);
    u8 down[10], removed[4]; memcpy(down, entries[0].down, 10); memcpy(removed, entries[0].removed, 4);
    const u64 k = keyOf(entries[0]); uint16_t br[128]; const int nb = breaks(entries[0], br), rank = rankNumber(entries[0], nb);
    static ps::Pool seenPool, todoPool, exitPool; seenPool.budget = 1LL << 29; todoPool.budget = 1LL << 28; exitPool.budget = 1LL << 29;
    if (const char *e = getenv("CC_CACHE_KIB")) seenPool.budget = todoPool.budget = exitPool.budget = atoll(e) * 1024;
    const u64 began = ps::nanos();
    ps::Set seen, todo; seen.init(codec.space, &seenPool); todo.init(codec.space, &todoPool);
    u64 pending = 0;
    for (auto &e : entries) { if (filterIn && lost(e)) continue; const u64 i = codec.rank(e); if (seen.set(i)) { todo.set(i); pending++; } }
    std::map<std::string, Exit> exits; u64 positions = 0, moves = 0, deals = 0, wins = 0, arrivalsOut = 0, winExits = 0;
    std::vector<ps::u64> w(ps::WORDS); static State p;
    while (pending) for (u64 pg = 0; pg < todo.pages; pg++) {
        if (!todo.take(pg, w.data())) continue;
        for (int word = 0; word < ps::WORDS; word++) for (u64 bits = w[word]; bits; bits &= bits - 1) {
            codec.unrank((pg << ps::PAGEBITS) + (u64)word * 64 + __builtin_ctzll(bits), down, removed, p);
            pending--; positions++;
            if (p.removed[0] + p.removed[1] + p.removed[2] + p.removed[3] == 8) wins++;
            successors(p, [&](const State &s, bool deal) {
                (deal ? deals : moves)++;
                uint16_t b[128]; const int n = breaks(s, b);
                if (keyOf(s) == k && n == nb) { const u64 j = codec.rank(s); if (seen.set(j)) { todo.set(j); pending++; } return; }
                if (rankNumber(s, n) <= rank) FATAL(8, "INTERNAL: successor not after parent");
                arrivalsOut++;
                if (s.removed[0] + s.removed[1] + s.removed[2] + s.removed[3] == 8) winExits++;
                Exit &x = exits[classKey(s)];
                if (!x.codec) { x.codec.reset(new Codec(s)); memcpy(x.down, s.down, 10); memcpy(x.removed, s.removed, 4); x.set.init(x.codec->space, &exitPool);
                    if (saveRetained) x.retained.init(x.codec->space, &exitPool); }
                const u64 j = x.codec->rank(s);
                // a condemned exit keeps its bit, so that it is tested once
                if (x.set.set(j) && !(filterOut && lost(s))) {
                    x.n++;
                    if (saveRetained) x.retained.set(j);
                }
            });
        }
    }
    u64 distinct = 0; for (auto &e : exits) distinct += e.second.n;
    if (getenv("CC_STATS")) { fprintf(stderr, "closure %.2f s", (ps::nanos() - began) / 1e9); for (ps::Pool *p : {&seenPool, &todoPool, &exitPool}) fprintf(stderr, " | peak %.2f MiB, packs %llu (%.1f us each), unpacks %llu (%.1f us each)", p->peakBytes / 1048576.0, (unsigned long long)p->packs.load(), p->packs ? p->packNanos / 1e3 / p->packs : 0.0, (unsigned long long)p->unpacks.load(), p->unpacks ? p->unpackNanos / 1e3 / p->unpacks : 0.0); fprintf(stderr, "  [reached | waiting | exits]\n"); }
    if (check) {   // the same closure with full positions in a hash set
        std::unordered_set<std::string> in, out; std::vector<std::string> stack; static State a;
        for (auto &e : entries) { if (filterIn && lost(e, false)) continue; const std::string r = record(e); if (in.insert(r).second) stack.push_back(r); }
        u64 m = 0, d = 0;
        while (!stack.empty()) {
            const std::string r = stack.back(); stack.pop_back(); unpack((const u8 *)r.data(), a);
            successors(a, [&](const State &s, bool deal) {
                (deal ? d : m)++; uint16_t b[128]; const std::string t = record(s);
                if (keyOf(s) == k && breaks(s, b) == nb) { if (in.insert(t).second) stack.push_back(t); } else if (!filterOut || !lost(s, false)) out.insert(t);
            });
        }
        for (u64 pg = 0; pg < seen.pages; pg++) if (seen.read(pg, w.data()))
            for (int i = 0; i < ps::WORDS; i++) for (u64 bits = w[i]; bits; bits &= bits - 1) {
                codec.unrank((pg << ps::PAGEBITS) + (u64)i * 64 + __builtin_ctzll(bits), down, removed, a);
                if (!in.count(record(a))) FATAL(12, "CHECK FAILED: unexpected reached position");
            }
        if (in.size() != positions || out.size() != distinct || m != moves || d != deals)
            FATAL(12, "CHECK FAILED: hash set %zu positions %zu exits %llu moves %llu deals; index %llu %llu %llu %llu", in.size(), out.size(), (unsigned long long)m, (unsigned long long)d, (unsigned long long)positions, (unsigned long long)distinct, (unsigned long long)moves, (unsigned long long)deals);
        for (auto &e : exits) { static State s; for (u64 pg = 0; pg < e.second.set.pages; pg++) if ((saveRetained ? e.second.retained : e.second.set).read(pg, w.data())) for (int i = 0; i < ps::WORDS; i++) for (u64 bits = w[i]; bits; bits &= bits - 1) {
            e.second.codec->unrank((pg << ps::PAGEBITS) + (u64)i * 64 + __builtin_ctzll(bits), e.second.down, e.second.removed, s);
            if (!out.erase(record(s))) FATAL(12, "CHECK FAILED: an exit is not in the hash set's exits");
        } }
        if (!out.empty()) FATAL(12, "CHECK FAILED: %zu exits missing", out.size());
        printf("CHECK PASSED: plain hash set gives the same positions, exits, moves and deals\n");
    }
    if (!exitsPath.empty()) {
        FILE *o = fopen(exitsPath.c_str(), "w"); if (!o) FATAL(5, "cannot write %s", exitsPath.c_str());
        for (auto &e : exits) { static State s; for (u64 pg = 0; pg < e.second.set.pages; pg++) if ((saveRetained ? e.second.retained : e.second.set).read(pg, w.data())) for (int i = 0; i < ps::WORDS; i++) for (u64 bits = w[i]; bits; bits &= bits - 1) {
            e.second.codec->unrank((pg << ps::PAGEBITS) + (u64)i * 64 + __builtin_ctzll(bits), e.second.down, e.second.removed, s);
            fprintf(o, "%s\n", text(s).c_str());
        } }
        if (fclose(o)) FATAL(5, "cannot write %s", exitsPath.c_str());
    }
    printf("%s\nentries %llu\nconfigurations %llu\npositions %llu\nmoves %llu\ndeals %llu\nwins %llu\narrivals out %llu\ndistinct exits %llu\nexit classes %zu\nmoves into a won position %llu\n",
           supportBudget ? "PRUNED by the support rule: these counts are not an enumeration" : "UNPRUNED: every legal move of every reached position was followed",
           (unsigned long long)given, (unsigned long long)codec.space, (unsigned long long)positions, (unsigned long long)moves, (unsigned long long)deals, (unsigned long long)wins,
           (unsigned long long)arrivalsOut, (unsigned long long)distinct, exits.size(), (unsigned long long)winExits);
    if (supportBudget) printf("mode %s\nbudget %llu\n", mode.c_str(), (unsigned long long)supportBudget);
    if (supportBudget) printf("support tests %llu\ncondemned %llu\nof those with a cleared column or completed run not excluded %llu\nover budget %llu\nsupport seconds %.2f\n", (unsigned long long)tested, (unsigned long long)condemned, (unsigned long long)eventOpen, (unsigned long long)overBudget, supportSeconds);
}
