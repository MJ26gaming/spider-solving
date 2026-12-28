// export DECK SEGMENTDIR CLASSKEYHEX : the entry positions of one class held in a checkpoint, one text line each (built from classclose.cpp)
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
#include <dirent.h>
#include <map>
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

int main(int argc, char **argv) {
    loadDeck(argv[1]); const std::string dir = argv[2], want = argv[3];
    std::unique_ptr<Codec> codec; std::set<u64> pagesSeen; std::map<u64, std::vector<ps::u64>> page; u8 down[10], removed[4];
    std::vector<std::string> names; DIR *d = opendir(dir.c_str()); while (dirent *e = readdir(d)) if (!strncmp(e->d_name, "s_", 2)) names.push_back(e->d_name); closedir(d);
    for (auto &name : names) {
        FILE *f = fopen((dir + "/" + name).c_str(), "rb"); std::string s; char buf[1 << 16]; size_t n; while ((n = fread(buf, 1, sizeof buf, f))) s.append(buf, n); fclose(f);
        uint32_t ncls; memcpy(&ncls, &s[9], 4); size_t at = 13;
        for (uint32_t i = 0; i < ncls; i++) {
            uint32_t len; memcpy(&len, &s[at], 4); at += 4; const std::string rec = s.substr(at, len); at += len; u64 pages; memcpy(&pages, &s[at + 16], 8); at += 24;
            static State q; unpack((const u8 *)rec.data(), q); const std::string k = classKey(q); std::string hex; char b[3]; for (unsigned char c : k) { snprintf(b, 3, "%02x", c); hex += b; }
            const bool mine = hex == want;
            if (mine && !codec) { codec.reset(new Codec(q)); memcpy(down, q.down, 10); memcpy(removed, q.removed, 4); }
            for (u64 p = 0; p < pages; p++) { u64 idx; uint32_t z; memcpy(&idx, &s[at], 8); memcpy(&z, &s[at + 8], 4); at += 12;
                if (mine) { std::vector<ps::u64> w(ps::WORDS); if (ZSTD_decompress(w.data(), ps::BYTES, &s[at], z) != (size_t)ps::BYTES) FATAL(9, "bad page"); auto &dst = page[idx]; if (dst.empty()) dst = w; else for (int j = 0; j < ps::WORDS; j++) dst[j] |= w[j]; }
                at += z; }
        }
    }
    if (!codec) FATAL(2, "class not found");
    u64 n = 0; static State out;
    for (auto &kv : page) for (int i = 0; i < ps::WORDS; i++) for (u64 bits = kv.second[i]; bits; bits &= bits - 1) { codec->unrank((kv.first << ps::PAGEBITS) + (u64)i * 64 + __builtin_ctzll(bits), down, removed, out); printf("%s\n", text(out).c_str()); n++; }
    fprintf(stderr, "%llu entry positions, %llu configurations\n", (unsigned long long)n, (unsigned long long)codec->space);
}
