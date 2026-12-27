// Support rule: a sound loss test that keeps working after the first emptied column. Argument in docs/proofs.md, section "Support certificate".
// The position is relaxed to: which cards have never moved, how many stock rows are dealt, which runs are done. Everything that has moved is assumed to be
// arranged in whatever way is most convenient, subject to one law: a moved card lies on a card of the next rank or on the floor of a cleared column, one card per place.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <unordered_set>
#include <vector>
#include "spider/card.hpp"
namespace spider {
struct SupportResult { bool lost = false, limit = false, event = false;  // event: the abstraction could not exclude an emptied column or a completed run
    std::size_t states = 0; };

template <int NC, int NR>
class Support {
public:
    struct S {
        std::uint8_t h[NC] = {}, m[NC] = {}, stage = 0, comp[4] = {};  // h: unmoved root cards; m: unmoved stock cards, bit = row
        bool operator==(const S& o) const { return !std::memcmp(this, &o, sizeof(S)); }
    };
    struct H { std::size_t operator()(const S& s) const { const auto* p = reinterpret_cast<const std::uint8_t*>(&s); std::uint64_t h = 1469598103934665603ull; for (std::size_t i = 0; i < sizeof(S); ++i) h = (h ^ p[i]) * 1099511628211ull; return h ^ h >> 29; } };
private:
    const Card* const* col; const Card* stock; int rows; int rootCount[4][16] = {}, need[4] = {};
    int down[NC] = {};  // face-down root cards per column; 0: not used (weaker, still sound)
    int act[4][16], A[16], U[16], free_ = 0, need_ = 0, slack[16];

    void counts(const S& s) {
        std::memset(act, 0, sizeof act); std::memset(A, 0, sizeof A); std::memset(U, 0, sizeof U); free_ = 0;
        for (int u = 0; u < 4; ++u) for (int r = 1; r <= NR; ++r) act[u][r] = rootCount[u][r] - s.comp[u];
        for (int i = 0; i < s.stage * NC; ++i) ++act[suitOf(stock[i])][rankOf(stock[i])];
        for (int c = 0; c < NC; ++c) {
            for (int i = 0; i < s.h[c]; ++i) --act[suitOf(col[c][i])][rankOf(col[c][i])];
            if (s.h[c]) ++U[rankOf(col[c][s.h[c] - 1])]; else ++free_;
            for (int j = 0; j < s.stage; ++j) if (s.m[c] >> j & 1) { const Card w = stock[j * NC + c]; --act[suitOf(w)][rankOf(w)]; ++U[rankOf(w)]; }
        }
        for (int u = 0; u < 4; ++u) for (int r = 1; r <= NR; ++r) A[r] += act[u][r];
    }
    // Floors needed by the law, and how many places on cards of each rank would then stay open. Call after every change of A or U.
    void weigh() { need_ = A[NR]; for (int r = 1; r < NR; ++r) { slack[r + 1] = A[r + 1] + U[r + 1] - A[r]; need_ += std::max(0, -slack[r + 1]); } slack[1] = 100; }
    // Floors needed when one card of rank x and another card of rank y must lie open (0: none).
    int floors(int x = 0, int y = 0) const {
        if (x && x == y) return need_ + (slack[x] <= 0 ? 2 : slack[x] == 1);
        return need_ + (x && slack[x] <= 0) + (y && slack[y] <= 0);
    }
    // Before the first event, the structural rule (stuck.hpp) applied to the abstract state: moved cards count as set free from the start. True: no column can ever be emptied and no run completed.
    bool noEvent(const S& s) const {
        struct Item { Card k; bool dealt; int at; }; Item keep[NC][120]; int m[NC]; std::uint32_t freed[4] = {}, any = 0;
        for (int u = 0; u < 4; ++u) for (int r = 1; r <= NR; ++r) if (act[u][r] > 0) freed[u] |= 1u << r, any |= 1u << r;
        for (int c = 0; c < NC; ++c) { m[c] = 0; for (int i = 0; i < s.h[c]; ++i) keep[c][m[c]++] = {col[c][i], false, i}; for (int j = 0; j < s.stage; ++j) if (s.m[c] >> j & 1) keep[c][m[c]++] = {stock[j * NC + c], true, 99}; }
        for (int row = s.stage;; ++row) {
            for (bool again = true; again;) {
                again = false; std::uint32_t landing = any; for (int c = 0; c < NC; ++c) if (m[c]) landing |= 1u << rankOf(keep[c][m[c] - 1].k);
                for (int c = 0; c < NC; ++c) {
                    int cut = -1;
                    for (int i = m[c] - 1; i >= 0; --i) {
                        const Card x = keep[c][i].k; const int r = rankOf(x);
                        if (i + 1 < m[c]) { const auto& y = keep[c][i + 1]; if (!y.dealt && keep[c][i].at < down[c]) break; if (suitOf(y.k) != suitOf(x) || rankOf(y.k) >= r) break; const std::uint32_t gap = (1u << r) - (2u << rankOf(y.k)); if (gap && (!y.dealt || (freed[suitOf(x)] & gap) != gap)) break; }
                        if (r == NR) { const std::uint32_t below = (1u << rankOf(keep[c][m[c] - 1].k)) - 2; if ((freed[suitOf(x)] & below) == below) return false; break; }
                        if (landing >> (r + 1) & 1) cut = i;
                    }
                    if (cut >= 0) { for (int j = cut; j < m[c]; ++j) { freed[suitOf(keep[c][j].k)] |= 1u << rankOf(keep[c][j].k); any |= 1u << rankOf(keep[c][j].k); } m[c] = cut; again = true; }
                }
            }
            for (int c = 0; c < NC; ++c) if (!m[c]) return false;
            if (row == rows) return true;
            for (int c = 0; c < NC; ++c) keep[c][m[c]++] = {stock[row * NC + c], true, 99};
        }
    }
    // Something of a rank in `ranks` lies open and, at the same time, one of rank `x`.
    bool anyOpen(std::uint32_t ranks, int x, int have) const {
        for (int q = 1; q <= NR; ++q) if (ranks >> q & 1 && floors(q, x) <= have) return true;
        return false;
    }
public:
    // column: root position bottom to top; stock: rows still to come. goal: runs needed is implied by the cards present.
    Support(const Card* const* column, const int* length, const Card* stk, int nrows, const std::uint8_t* hidden = nullptr) : col(column), stock(stk), rows(nrows) {
        // Order rule: a face-down card is turned up only after the card on it has left, so no two of them, and no face-down card with the root card on it, leave in one unit.
        if (hidden) for (int c = 0; c < NC; ++c) down[c] = hidden[c];
        for (int c = 0; c < NC; ++c) rootFull &= length[c] > 0;
        for (int c = 0; c < NC; ++c) { root.h[c] = std::uint8_t(length[c]); for (int i = 0; i < length[c]; ++i) ++rootCount[suitOf(col[c][i])][rankOf(col[c][i])]; }
        for (int u = 0; u < 4; ++u) need[u] = rootCount[u][NR];
        for (int i = 0; i < rows * NC; ++i) if (rankOf(stock[i]) == NR) ++need[suitOf(stock[i])];
    }
    // Structural rule on the first position alone: true if no column can ever be emptied and no run completed. False if there is an empty column already.
    bool stuck() { counts(root); return rootFull && noEvent(root); }
    // Every column still has an unmoved root card, and the structural rule shows that no column can be cleared and no further run completed; some run is missing.
    bool quiet(const S& s) { counts(s); return !free_ && !(s.stage == rows && std::equal(need, need + 4, s.comp)) && noEvent(s); }
    const S& start() const { return root; }
    SupportResult run(std::size_t limit) {
        SupportResult r; std::unordered_set<S, H> seen; std::vector<S> todo;
        const auto push = [&](const S& s) { if (seen.insert(s).second) todo.push_back(s); };
        push(root);
        while (!todo.empty()) {
            const S s = todo.back(); todo.pop_back();
            if (s.comp[0] | s.comp[1] | s.comp[2] | s.comp[3]) r.event = true;
            for (int c = 0; c < NC; ++c) if (!s.h[c]) r.event = true;
            if (seen.size() > limit) { r.limit = true; r.states = seen.size(); return r; }
            if (expand(s, push)) { r.states = seen.size(); return r; }  // a win cannot be excluded
        }
        r.lost = true; r.states = seen.size();
        return r;
    }
    // Calls push for every successor of s; true if s is a won state. Every step deals a row, frees cards or completes a run, so the graph has no cycles.
    template <class Push> bool expand(const S& s, Push&& push) {
            counts(s);
            if (s.stage == rows && std::equal(need, need + 4, s.comp)) return true;
            if (rootFull && !free_ && !(s.comp[0] | s.comp[1] | s.comp[2] | s.comp[3]) && noEvent(s)) return false;
            // Stock row. Every cleared column must hold a moved card.
            if (s.stage < rows) {
                int moved = 0; for (int k = 1; k <= NR; ++k) moved += A[k];
                if (moved >= free_) { S n = s; for (int c = 0; c < NC; ++c) n.m[c] |= std::uint8_t(1 << s.stage); ++n.stage; push(n); }
            }
            for (int c = 0; c < NC; ++c) {
                // Unmoved cards of the column from the top down. Those that could belong to one suited run are peeled off one by one.
                S n = s; int have = free_, low = 0, suit = -1, peeled[NR + 1], np = 0; bool rootGone = false;
                while (n.h[c] || n.m[c]) {
                    const bool dealt = n.m[c]; const int j = dealt ? 31 - __builtin_clz(n.m[c]) : 0;
                    const Card z = dealt ? stock[j * NC + c] : col[c][n.h[c] - 1]; const int zr = rankOf(z), zs = suitOf(z);
                    if (!dealt && rootGone && n.h[c] <= down[c]) break;
                    if (np) {  // must continue the run upwards; gaps are filled by moved cards of the suit
                        if (zs != suit || zr <= low) break;
                        bool ok = true; const int prev = rankOf(Card(peeled[np - 1])); for (int k = prev + 1; k < zr; ++k) ok &= act[suit][k] > 0;
                        if (!ok) break;
                    } else suit = zs;
                    low = zr; peeled[np++] = z;
                    if (dealt) n.m[c] ^= std::uint8_t(1 << j); else --n.h[c], rootGone = true;
                    ++act[zs][zr]; ++A[zr]; --U[zr];
                    const bool floor = !dealt && !n.h[c];
                    if (floor) ++have;
                    if (!dealt && n.h[c]) ++U[rankOf(col[c][n.h[c] - 1])];
                    weigh();
                    // what lies right under z: a known card, the floor, or for a dealt card some moved card or the next unmoved one
                    std::uint32_t below = 0;
                    if (dealt) { for (int q = 1; q <= NR; ++q) if (A[q]) below |= 1u << q; }
                    if (n.m[c]) below |= 1u << rankOf(stock[(31 - __builtin_clz(n.m[c])) * NC + c]); else if (n.h[c]) below |= 1u << rankOf(col[c][n.h[c] - 1]);
                    // Move: the run on z ends in some rank t whose card is open, and what lay under z is open.
                    if (zr < NR || have) {
                        bool ok = false;
                        for (int t = rankOf(Card(peeled[0])); t >= 1 && !ok; --t) { if (t < rankOf(Card(peeled[0])) && !act[suit][t]) break; ok = floor ? floors(t) <= have - 1 : anyOpen(below, t, have); }
                        if (ok) push(n);
                    }
                    // Completion of the run in this column: its king is z, or a moved king on the floor.
                    if (zr == NR || (!n.h[c] && !n.m[c] && !floor && act[suit][NR])) {
                        bool all = true; for (int k = 1; k <= NR; ++k) all &= act[suit][k] > 0;
                        if (all) {
                            for (int k = 1; k <= NR; ++k) { --act[suit][k]; --A[k]; }
                            weigh();
                            S q = n; ++q.comp[suit];
                            if (zr != NR || floor ? floors() <= have - 1 : anyOpen(below, 0, have)) push(q);
                            for (int k = 1; k <= NR; ++k) { ++act[suit][k]; ++A[k]; }
                        }
                    }
                    if (zr == NR) break;
                }
                counts(s);
            }
            // A run of moved cards only; its king stands on a floor, which is then clear.
            for (int u = 0; u < 4; ++u) {
                bool all = true; for (int k = 1; k <= NR; ++k) all &= act[u][k] > 0;
                if (!all) continue;
                for (int k = 1; k <= NR; ++k) { --act[u][k]; --A[k]; }
                weigh();
                S n = s; ++n.comp[u]; if (floors() <= free_ - 1) push(n);
                for (int k = 1; k <= NR; ++k) { ++act[u][k]; ++A[k]; }
            }
            return false;
    }
private:
    S root; bool rootFull = true;
};
template <int NC, int NR>
SupportResult supportProof(const Card* const* column, const int* length, const Card* stock, int rows, std::size_t limit, const std::uint8_t* hidden = nullptr) { return Support<NC, NR>(column, length, stock, rows, hidden).run(limit); }
}  // namespace spider
