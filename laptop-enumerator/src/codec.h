// Exact class-relative numbering of positions.
// A class fixes the layer and every column's frozen part. What varies: how many movable cards each column holds (they descend
// in rank from the frozen card, or from any rank on a column with nothing frozen) and their suits.
//   index = layout number * (number of suit orders) + suit order number
// Columns that may be swapped (stage 5, no face-down cards, identical frozen part) are kept in non-decreasing order, so a
// position has exactly one index. Some indices are not canonical and are never used.
#pragma once
#include "classdef.h"
#include <array>
#include <memory>

struct SuitTable {                        // all orders of one rank's movable suits
    std::vector<uint16_t> order;          // 2 bits per holder, holders in column order
    std::vector<int> index;               // inverse of order
};
static const SuitTable &suitTable(const int cnt[4]) {
    static std::mutex m; static std::map<std::array<int, 4>, std::unique_ptr<SuitTable>> all;
    std::lock_guard<std::mutex> g(m);
    auto &p = all[{cnt[0], cnt[1], cnt[2], cnt[3]}];
    if (!p) {
        p.reset(new SuitTable); p->index.assign(1 << 16, -1);
        std::vector<int> v; for (int s = 0; s < 4; s++) for (int j = 0; j < cnt[s]; j++) v.push_back(s);
        do { uint16_t c = 0; for (size_t i = 0; i < v.size(); i++) c |= v[i] << (2 * i); p->index[c] = (int)p->order.size(); p->order.push_back(c); } while (std::next_permutation(v.begin(), v.end()));
    }
    return *p;
}

struct Codec {
    struct Slot { int column; std::string frozen; int anchor; bool loose, tied; };   // anchor -1: nothing frozen
    int stage = 0; u64 key = 0; std::vector<Slot> slot; std::array<int, 13> total{};
    const SuitTable *suit[13]; u64 stride[13], suitSpace = 1, layouts = 0, space = 0;
    std::unordered_map<u64, u64> memo;

    // interval of a column's movable cards for a choice: anchored: choice = length; free: 0 = empty, else (start, length)
    static void interval(const Slot &s, int choice, int &start, int &len) {
        if (s.anchor >= 0) { start = s.anchor - 1; len = choice; return; }
        if (!choice) { start = 0; len = 0; return; }
        int c = 1, r = 0; while (choice >= c + r + 1) { c += r + 1; r++; }
        start = r; len = choice - c + 1;
    }
    static int lastChoice(const Slot &s) { return s.anchor >= 0 ? s.anchor : 91; }
    static u64 memoKey(int col, int prev, const std::array<int, 13> &rem) {
        u64 k = 0; for (int r = 0; r < 13; r++) k = k << 4 | rem[r];
        return k << 11 | (u64)col << 7 | prev;
    }
    u64 count(int col, int prev, std::array<int, 13> &rem, int left) {
        if (col == (int)slot.size()) return left == 0;
        if (!slot[col].tied) prev = 0;
        const u64 mk = memoKey(col, prev, rem);
        auto it = memo.find(mk); if (it != memo.end()) return it->second;
        u64 sum = 0;
        for (int ch = prev; ch <= lastChoice(slot[col]); ch++) if (__builtin_add_overflow(sum, step(col, ch, rem, left), &sum)) FATAL(12, "layout count overflow");
        memo.emplace(mk, sum);
        return sum;
    }
    u64 step(int col, int ch, std::array<int, 13> &rem, int left) {   // layouts that give column col this choice
        int s, len; interval(slot[col], ch, s, len);
        for (int j = 0; j < len; j++) if (s - j < 0 || !rem[s - j]) return 0;
        for (int j = 0; j < len; j++) rem[s - j]--;
        const u64 n = count(col + 1, ch, rem, left - len);
        for (int j = 0; j < len; j++) rem[s - j]++;
        return n;
    }

    explicit Codec(const State &q) {
        stage = q.stage; key = keyOf(q);
        std::vector<Slot> fixed, loose;
        int m[13][4] = {{0}};
        for (int i = 0; i < 10; i++) {
            const int top = frozenTop(q, i);
            Slot s{i, std::string((const char *)q.c[i] + q.down[i], top - q.down[i]), top ? rankOf(q.c[i][top - 1]) : -1, q.stage == 5 && !q.down[i], false};
            (s.loose ? loose : fixed).push_back(s);
            for (int j = top; j < q.n[i]; j++) m[rankOf(q.c[i][j])][suitOf(q.c[i][j])]++;
        }
        std::sort(loose.begin(), loose.end(), [](const Slot &a, const Slot &b) { return a.frozen < b.frozen; });
        for (size_t i = 1; i < loose.size(); i++) loose[i].tied = loose[i].frozen == loose[i - 1].frozen;
        slot = fixed; slot.insert(slot.end(), loose.begin(), loose.end());
        int left = 0;
        for (int r = 0; r < 13; r++) { total[r] = m[r][0] + m[r][1] + m[r][2] + m[r][3]; left += total[r]; suit[r] = &suitTable(m[r]); }
        for (int r = 0; r < 13; r++) { stride[r] = suitSpace; if (__builtin_mul_overflow(suitSpace, (u64)suit[r]->order.size(), &suitSpace)) FATAL(12, "suit space overflow"); }
        std::array<int, 13> rem = total;
        layouts = count(0, 0, rem, left);
        if (__builtin_mul_overflow(layouts, suitSpace, &space) || space >= (1ULL << 46)) FATAL(12, "space overflow");
    }

    // position -> index. The position must belong to this class.
    u64 rank(const State &q) const {
        struct Col { int choice, len; uint32_t suits; const std::string *frozen; };
        Col col[10]; std::string frozen[10]; int loose[10], nl = 0;
        for (int i = 0; i < 10; i++) {
            const int top = frozenTop(q, i), len = q.n[i] - top;
            uint32_t sv = 0; for (int j = 0; j < len; j++) sv = sv << 2 | suitOf(q.c[i][top + j]);
            frozen[i].assign((const char *)q.c[i] + q.down[i], top - q.down[i]);
            int choice = len;
            if (!top && len) { const int s = rankOf(q.c[i][0]); choice = 1 + s * (s + 1) / 2 + len - 1; }
            col[i] = {choice, len, sv, &frozen[i]};
            if (q.stage == 5 && !q.down[i]) loose[nl++] = i;
        }
        std::sort(loose, loose + nl, [&](int a, int b) {
            const Col &x = col[a], &y = col[b];
            if (*x.frozen != *y.frozen) return *x.frozen < *y.frozen;
            if (x.choice != y.choice) return x.choice < y.choice;
            return x.suits < y.suits;
        });
        u64 layout = 0; std::array<int, 13> rem = total; int left = 0; for (int r = 0; r < 13; r++) left += rem[r];
        uint32_t code[13] = {0}; int holders[13] = {0}; int prev = 0, li = 0;
        for (int c = 0; c < (int)slot.size(); c++) {
            const Slot &sl = slot[c];
            const Col &x = col[sl.loose ? loose[li++] : sl.column];
            if (*x.frozen != sl.frozen) FATAL(12, "INTERNAL: position outside its class");
            for (int ch = sl.tied ? prev : 0; ch < x.choice; ch++) layout += lookup(c, ch, rem, left);
            int s, len; interval(sl, x.choice, s, len);
            for (int j = 0; j < len; j++) {
                const int r = s - j;
                code[r] |= ((x.suits >> (2 * (len - 1 - j))) & 3) << (2 * holders[r]++);
                if (--rem[r] < 0) FATAL(12, "INTERNAL: more movable cards than the class holds");
            }
            left -= len; prev = x.choice;
        }
        u64 sidx = 0;
        for (int r = 0; r < 13; r++) { const int ix = suit[r]->index[code[r]]; if (ix < 0 || holders[r] != total[r]) FATAL(12, "INTERNAL: suit multiset changed"); sidx += stride[r] * ix; }
        return layout * suitSpace + sidx;
    }
    u64 lookup(int col, int ch, std::array<int, 13> &rem, int left) const {   // read-only form of step(), safe for threads
        int s, len; interval(slot[col], ch, s, len);
        for (int j = 0; j < len; j++) if (s - j < 0 || !rem[s - j]) return 0;
        for (int j = 0; j < len; j++) rem[s - j]--;
        u64 n;
        if (col + 1 == (int)slot.size()) n = left - len == 0;
        else { auto it = memo.find(memoKey(col + 1, slot[col + 1].tied ? ch : 0, rem)); n = it == memo.end() ? 0 : it->second; }
        for (int j = 0; j < len; j++) rem[s - j]++;
        return n;
    }

    // index -> position
    void unrank(u64 index, const u8 down[10], const u8 removed[4], State &q) const {
        u64 layout = index / suitSpace, sidx = index % suitSpace;
        uint16_t code[13]; for (int r = 0; r < 13; r++) { code[r] = suit[r]->order[sidx % suit[r]->order.size()]; sidx /= suit[r]->order.size(); }
        q.stage = stage; memcpy(q.removed, removed, 4); memcpy(q.down, down, 10);
        std::array<int, 13> rem = total; int left = 0; for (int r = 0; r < 13; r++) left += rem[r];
        int holders[13] = {0}, prev = 0, li = 0, looseCol[10], nl = 0;
        for (int i = 0; i < 10; i++) if (stage == 5 && !down[i]) looseCol[nl++] = i;
        for (int c = 0; c < (int)slot.size(); c++) {
            const Slot &sl = slot[c];
            int ch = sl.tied ? prev : 0;
            for (;; ch++) { const u64 n = lookup(c, ch, rem, left); if (layout < n) break; layout -= n; }
            const int at = sl.loose ? looseCol[li++] : sl.column;
            int n = 0;
            for (; n < down[at]; n++) q.c[at][n] = orig[at][n];
            for (char x : sl.frozen) q.c[at][n++] = (u8)x;
            int s, len; interval(sl, ch, s, len);
            for (int j = 0; j < len; j++) {
                const int r = s - j, su = (code[r] >> (2 * holders[r]++)) & 3;
                q.c[at][n++] = (u8)(1 + su * 13 + r); rem[r]--;
            }
            q.n[at] = n; left -= len; prev = ch;
        }
    }
};
