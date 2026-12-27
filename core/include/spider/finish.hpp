// Constructive proof of the finishing theorem (docs/proofs.md, "A sufficient condition for victory").
// Stock used up. A chain is a stretch of cards in one column, each one rank below the card under it, any suits. If all cards are face up, every column is one chain and one column is empty, the position is won by `sortChains`.
// `finish` first tries to bring a position into that form by moving whole chains; a false return says nothing about the position.
#pragma once
#include <memory>
#include <vector>
#include "spider/board.hpp"
namespace spider {
class Finisher {
    Board<>& b; std::vector<Move>& out; Undo u;
    void go(int f, int t, int n) { const Move m{std::uint8_t(f), std::uint8_t(t), std::uint8_t(n)}; b.make(m, u); out.push_back(m); }
    int top(int c) const { return rankOf(b.card[c][b.len[c] - 1]); }
    // First index of the chain at the end of column c, counting face-down cards too (they turn up as the cards above leave).
    int chainStart(int c) const { int i = b.len[c] - 1; while (i > 0 && rankOf(b.card[c][i - 1]) == rankOf(b.card[c][i]) + 1) --i; return i; }
    // Pieces that travel separately: suited stretches; a face-down card is a piece of its own.
    int pieces(int c, int from) const { int n = 1; for (int i = from + 1; i < b.len[c]; ++i) n += b.card[c][i - 1] != b.card[c][i] + 1 || i <= b.hidden[c]; return n; }
    std::vector<int> empties() const { std::vector<int> e; for (int c = 0; c < 10; ++c) if (!b.len[c]) e.push_back(c); return e; }
    // The last `cards` cards of f go to t. Possible if they make at most 2^spare pieces. Counted afresh each time: pieces cut apart only by a face-down card join on the way.
    void carry(int cards, int f, int t, std::vector<int> spare) {
        const int from = b.len[f] - cards, n = pieces(f, from);
        if (n == 1) { go(f, t, cards); return; }
        const int x = spare.back(); spare.pop_back(); int h = std::min(n - 1, 1 << spare.size()), i = b.len[f] - 1;
        for (;; --i) if (b.card[f][i - 1] != b.card[f][i] + 1 || i <= b.hidden[f]) if (--h == 0) break;
        const int up = b.len[f] - i;
        carry(up, f, x, spare); carry(cards - up, f, t, spare); carry(up, x, t, spare);
    }
public:
    Finisher(Board<>& board, std::vector<Move>& moves) : b(board), out(moves) {}
    int breaks() const { int n = 0; for (int c = 0; c < 10; ++c) if (b.len[c]) for (int i = 1; i < b.len[c]; ++i) n += rankOf(b.card[c][i - 1]) != rankOf(b.card[c][i]) + 1; return n; }
    // The static condition: chains fit into ten columns with one to spare and each can be carried. Returns true only if victory is guaranteed.
    bool ready() const { if (b.dealsLeft() || b.hiddenTotal()) return false; int used = 0; for (int c = 0; c < 10; ++c) used += b.len[c] > 0; return used <= 9 && !breaks(); }
    void sortChains() {
        for (int k = 1; k < 13; ++k) {  // now every card of rank k carries its suited run down to the ace; put each run on a card k + 1 of its suit
            for (;;) {
                // a run k..A that heads its column goes onto any open k + 1
                int f = -1, t = -1;
                for (int c = 0; c < 10; ++c) if (b.len[c]) { if (rankOf(b.card[c][0]) == k) f = c; else if (top(c) == k + 1) t = c; }
                if (f >= 0) { if (t < 0) throw std::logic_error("no open card for a run"); go(f, t, k); continue; }
                // exchange two runs through the empty column until suits agree
                int x = -1, y = -1;
                const auto carrier = [&](int c) { return b.card[c][b.len[c] - k - 1]; }; const auto run = [&](int c) { return b.card[c][b.len[c] - k]; };
                for (int c = 0; c < 10 && x < 0; ++c) if (b.len[c] && top(c) == 1 && suitOf(carrier(c)) != suitOf(run(c))) x = c;  // columns that end higher hold no run yet
                if (x < 0) break;
                for (int c = 0; c < 10; ++c) if (c != x && b.len[c] && top(c) == 1 && suitOf(run(c)) == suitOf(carrier(x)) && suitOf(carrier(c)) != suitOf(run(c))) y = c;
                const auto e = empties(); if (y < 0 || e.empty()) throw std::logic_error("exchange impossible");
                go(x, e[0], k); go(y, x, k); go(e[0], y, k);
            }
        }
    }
    bool finish() {
        if (b.dealsLeft()) return false;
        for (int guard = 0; guard < 400; ++guard) {
            if (b.done == 8) return true;
            auto e = empties(); const int E = int(e.size());
            if (E && !breaks() && b.hiddenTotal()) {  // chains may still hold face-down cards: lift what lies on them and put it back
                int c = 0; while (!b.hidden[c]) ++c;
                if (pieces(c, 1) > (1 << (E - 1))) return false;
                const int t = e.back(), n = b.len[c] - 1; e.pop_back(); carry(n, c, t, e); if (b.len[t]) carry(b.len[t], t, c, e); continue;
            }
            if (E && !breaks()) { sortChains(); if (b.done != 8) throw std::logic_error("finishing theorem failed"); return true; }
            // a chain onto an open card of the next rank: always progress (one chain fewer)
            int bf = -1, bt = -1, bn = 99; bool whole = false;
            for (int c = 0; c < 10; ++c) if (b.len[c]) {
                const int s = chainStart(c), r = rankOf(b.card[c][s]), n = pieces(c, s); if (r == 13 || n > (1 << E)) continue;
                for (int t = 0; t < 10; ++t) if (t != c && b.len[t] && top(t) == r + 1 && (!s > whole || (!s == whole && n < bn))) bf = c, bt = t, bn = n, whole = !s;
            }
            if (bf >= 0) { carry(b.len[bf] - chainStart(bf), bf, bt, e); continue; }
            // otherwise a chain that lies on a wrong card goes to an empty column, preferring columns nearly cleared
            int cost = 1 << 20;
            for (int c = 0; E && c < 10; ++c) if (b.len[c]) {
                const int s = chainStart(c), n = pieces(c, s); if (!s || n > (1 << (E - 1))) continue;
                int left = 0; for (int i = 1; i <= s; ++i) left += rankOf(b.card[c][i - 1]) != rankOf(b.card[c][i]) + 1;
                if (left * 100 + n < cost) cost = left * 100 + n, bf = c;
            }
            if (bf < 0) return false;
            const int t = e.back(); e.pop_back(); carry(b.len[bf] - chainStart(bf), bf, t, e);
        }
        return false;
    }
};
}  // namespace spider
