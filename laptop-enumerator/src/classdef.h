// Read-only analysis helpers. Includes the verified enumerator for its state format and move rules.
#pragma once
#define main enum_main
#include "enum.cpp"
#undef main
#include <cmath>
#include <map>
#include <fcntl.h>

static void loadDeck(const char *deck) {
    u8 card[104], n[10] = {0};
    for (int i = 0; i < 104; i++) card[i] = 1 + (int)(strchr("CDHS", deck[2 * i + 1]) - "CDHS") * 13 + (int)(strchr("A23456789TJQK", deck[2 * i]) - "A23456789TJQK");
    for (int i = 0; i < 54; i++) orig[i % 10][n[i % 10]++] = card[i];
    for (int i = 0; i < 10; i++) origDown[i] = n[i] - 1;
    for (int i = 54; i < 104; i++) stockRow[(i - 54) / 10][(i - 54) % 10] = card[i];
}
static int frozenTop(const State &s, int i) {   // number of frozen cards in column i
    int top = s.down[i] ? s.down[i] + 1 : 0;
    for (int j = s.n[i] - 1; j > s.down[i]; j--)
        if (rankOf(s.c[i][j - 1]) != rankOf(s.c[i][j]) + 1) { top = j + 1; break; }
    return top;
}
// exact class key: layer bytes, then positional frozen parts, then (stage 5) the sorted frozen parts of columns without face-down cards
static std::string classKey(const State &s) {
    u64 k = keyOf(s); std::string out((const char *)&k, 6);
    std::vector<std::string> loose;
    for (int i = 0; i < 10; i++) {
        std::string f((const char *)s.c[i] + s.down[i], frozenTop(s, i) - s.down[i]);
        if (s.stage == 5 && !s.down[i]) { if (!f.empty()) loose.push_back(f); }
        else { out += f; out += '\0'; }
    }
    std::sort(loose.begin(), loose.end());
    for (auto &f : loose) { out += f; out += '\0'; }
    return out;
}
template <class F> static u64 eachRecord(const std::string &path, F f) {
    FILE *in = fopen(path.c_str(), "rb"); if (!in) FATAL(5, "cannot read %s", path.c_str());
    std::vector<u8> buf(1 << 24); size_t have = 0; u64 n = 0;
    for (;;) {
        size_t got = fread(buf.data() + have, 1, buf.size() - have, in); have += got; size_t pos = 0;
        while (pos + 6 <= have) { int len = recLen(&buf[pos]); if (pos + len > have) break; f(&buf[pos], len); n++; pos += len; }
        memmove(buf.data(), buf.data() + pos, have - pos); have -= pos;
        if (!got) break;
    }
    if (have) printf("note: incomplete tail of %zu bytes in %s (ignored)\n", have, path.c_str());
    fclose(in); return n;
}
