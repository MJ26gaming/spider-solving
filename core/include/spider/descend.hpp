// Descending-column theorem (docs/proofs.md): stock used up, one empty column, and in every column each card has a strictly lower rank than the card under it (gaps, mixed suits and
// face-down cards allowed). Then the position is won, and `Descend::sort` plays the win. Contains the finishing theorem of finish.hpp as a special case.
// `finish` first tries greedily to reach such a position from any position without stock. A false return says nothing about the position.
#pragma once
#include <stdexcept>
#include <vector>
#include "spider/board.hpp"
namespace spider {
template <int NC = 10, int NR = 13>
class Descend {
    using B = Board<NC, NR>;
    B& b; std::vector<Move>& out; Undo u;
    void go(int f, int t, int n) { const Move m{std::uint8_t(f), std::uint8_t(t), std::uint8_t(n)}; b.make(m, u); out.push_back(m); }
    int rank(int c, int i) const { return rankOf(b.card[c][i]); }
    int top(int c) const { return rank(c, b.len[c] - 1); }
    bool hasRun(int c, int k) const {  // the column ends with k, k-1, ..., ace of one suit
        if (b.len[c] < k) return false;
        for (int i = 1; i <= k; ++i) if (rank(c, b.len[c] - i) != i || suitOf(b.card[c][b.len[c] - i]) != suitOf(b.card[c][b.len[c] - 1])) return false;
        return true;
    }
    int pieces(int c, int from) const { int n = 1; for (int i = from + 1; i < b.len[c]; ++i) n += b.card[c][i - 1] != b.card[c][i] + 1 || i <= b.hidden[c]; return n; }
    int chainStart(int c) const { int i = b.len[c] - 1; while (i > 0 && rank(c, i - 1) == rank(c, i) + 1) --i; return i; }
    void carry(int cards, int f, int t, std::vector<int> spare) {  // at most 2^spare pieces of one chain
        const int from = b.len[f] - cards, n = pieces(f, from);
        if (n == 1) { go(f, t, cards); return; }
        const int x = spare.back(); spare.pop_back(); int h = std::min(n - 1, 1 << spare.size()), i = b.len[f] - 1;
        for (;; --i) if (b.card[f][i - 1] != b.card[f][i] + 1 || i <= b.hidden[f]) if (--h == 0) break;
        const int up = b.len[f] - i; carry(up, f, x, spare); carry(cards - up, f, t, spare); carry(up, x, t, spare);
    }
public:
    Descend(B& board, std::vector<Move>& moves) : b(board), out(moves) {}
    int empty() const { for (int c = 0; c < NC; ++c) if (!b.len[c]) return c; return -1; }
    std::vector<int> empties() const { std::vector<int> e; for (int c = 0; c < NC; ++c) if (!b.len[c]) e.push_back(c); return e; }
    int inversions() const { int n = 0; for (int c = 0; c < NC; ++c) for (int i = 1; i < b.len[c]; ++i) n += rank(c, i - 1) <= rank(c, i); return n; }
    bool ready() const { return !b.dealsLeft() && empty() >= 0 && !inversions(); }
    void sort() {
        for (int k = 1; k <= NR; ++k) for (;;) {
            // every card of rank k now carries its suited run down to the ace. Turn up those still face down.
            const int e = empty(); if (e < 0) throw std::logic_error("no empty column");
            int h = -1; for (int c = 0; c < NC; ++c) if (b.len[c] >= k && b.len[c] - k < b.hidden[c] && top(c) == 1 && rank(c, b.len[c] - k) == k) h = c;
            if (h >= 0) { const int n = b.len[h] - b.hidden[h]; go(h, e, n); go(e, h, n); continue; }
            if (k == NR) break;  // kings: only face-down ones were left to turn up, which completes their runs
            int f = -1, t = -1;
            for (int c = 0; c < NC; ++c) if (b.len[c]) { if (hasRun(c, k) && (b.len[c] == k || rank(c, b.len[c] - k - 1) != k + 1)) f = c; else if (top(c) == k + 1) t = c; }
            if (f >= 0) { if (t < 0) throw std::logic_error("no open card for a run"); go(f, t, k); continue; }
            int x = -1, y = -1;
            const auto wrong = [&](int c) { return hasRun(c, k) && b.len[c] > k && suitOf(b.card[c][b.len[c] - k - 1]) != suitOf(b.card[c][b.len[c] - k]); };
            for (int c = 0; c < NC && x < 0; ++c) if (wrong(c)) x = c;
            if (x < 0) break;
            for (int c = 0; c < NC; ++c) if (c != x && wrong(c) && suitOf(b.card[c][b.len[c] - k]) == suitOf(b.card[x][b.len[x] - k - 1])) y = c;
            if (y < 0) throw std::logic_error("exchange impossible");
            go(x, e, k); go(y, x, k); go(e, y, k);
        }
    }
    // Corollary for two or more empty columns: cut every column above each inversion. If the parts cut off are chains, at most e - 1 of them, and the j-th one moved has at most 2^(e - j) pieces,
    // then moving each to its own empty column leaves strictly descending columns and an empty one. Returns false, with nothing played, if the condition fails.
    bool settle() {
        if (b.dealsLeft()) return false;
        struct Part { int c, from, n; }; std::vector<std::vector<Part>> of(NC); int parts = 0;
        for (int c = 0; c < NC; ++c) { int end = b.len[c]; for (int i = b.len[c] - 1; i > 0; --i) if (rank(c, i - 1) <= rank(c, i)) {
            int n = 1; for (int j = i + 1; j < end; ++j) { if (rank(c, j - 1) != rank(c, j) + 1) return false; n += b.card[c][j - 1] != b.card[c][j] + 1 || j <= b.hidden[c]; }
            of[c].push_back({c, i, n}); ++parts; end = i; } }
        const int E = int(empties().size()); if (parts > E - 1) return false;
        std::vector<Part> order; std::vector<std::size_t> at(NC);  // among the parts now on top, the largest first
        for (int j = 1; j <= parts; ++j) { int pick = -1; for (int c = 0; c < NC; ++c) if (at[c] < of[c].size() && (pick < 0 || of[c][at[c]].n > of[pick][at[pick]].n)) pick = c; const Part x = of[pick][at[pick]++]; if (x.n > (1 << (E - j))) return false; order.push_back(x); }
        for (const auto& x : order) { auto e = empties(); const int t = e.back(); e.pop_back(); carry(b.len[x.c] - x.from, x.c, t, e); }
        if (!ready()) throw std::logic_error("corollary failed");
        sort(); return true;
    }
    bool finish() {
        if (b.dealsLeft()) return false;
        for (int guard = 0; guard < 400; ++guard) {
            if (ready()) { sort(); return true; }
            auto e = empties(); const int E = int(e.size()); int bf = -1, bt = -1, bn = 99; bool whole = false;
            for (int c = 0; c < NC; ++c) if (b.len[c]) {  // a chain onto an open card of the next rank
                const int s = chainStart(c), r = rank(c, s), n = pieces(c, s); if (r == NR || n > (1 << E)) continue;
                for (int t = 0; t < NC; ++t) if (t != c && b.len[t] && top(t) == r + 1 && (!s > whole || (!s == whole && n < bn))) bf = c, bt = t, bn = n, whole = !s;
            }
            if (bf >= 0) { carry(b.len[bf] - chainStart(bf), bf, bt, e); continue; }
            int cost = 1 << 20;
            for (int c = 0; E && c < NC; ++c) if (b.len[c]) {  // clear the way to an inversion: chains above the last one of the column
                const int s = chainStart(c), n = pieces(c, s); if (!s || n > (1 << (E - 1))) continue;
                int inv = 0, gaps = 0; for (int i = b.len[c] - 1; i > 0 && !inv; --i) { inv = rank(c, i - 1) <= rank(c, i); gaps += rank(c, i - 1) != rank(c, i) + 1; }
                if (inv && gaps * 100 + n < cost) cost = gaps * 100 + n, bf = c;
            }
            if (bf < 0) return false;
            const int t = e.back(); e.pop_back(); carry(b.len[bf] - chainStart(bf), bf, t, e);
        }
        return false;
    }
};
}  // namespace spider
