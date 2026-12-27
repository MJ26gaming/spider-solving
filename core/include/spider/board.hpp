// Optimized engine. NC columns, NR ranks per suit (templated so reduced games exercise the same code).
#pragma once
#include <algorithm>
#include <bit>
#include <cstring>
#include <string>
#include <stdexcept>
#include "spider/card.hpp"
#include "spider/weights.hpp"
namespace spider {
inline std::uint64_t mix64(std::uint64_t x) {
    x ^= x >> 32; x *= 0xd6e8feb86659fd93ull; x ^= x >> 32; x *= 0xd6e8feb86659fd93ull; x ^= x >> 32;
    return x;
}
struct Zobrist {
    std::uint64_t card[104][64], hidden[8], column[10];
    constexpr Zobrist() : card{}, hidden{}, column{} {
        std::uint64_t s = 0x243f6a8885a308d3ull;
        auto next = [&s] {
            s += 0x9e3779b97f4a7c15ull;
            std::uint64_t z = s;
            z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ull;
            z = (z ^ z >> 27) * 0x94d049bb133111ebull;
            return z ^ z >> 31;
        };
        for (auto& p : card) for (auto& v : p) v = next();
        for (auto& v : hidden) v = next();
        for (auto& v : column) v = next();
    }
};
extern const Zobrist kZobrist;

// 128 bytes. cards holds the columns back to back; bytes past the end are zero so that
// memcmp is exact state equality within one deal.
struct alignas(64) Packed {
    std::uint8_t cards[104], len[10], hidden[10], dealt, done, pad[2];
    bool operator==(const Packed& o) const { return !std::memcmp(this, &o, sizeof *this); }
};
static_assert(sizeof(Packed) == 128);

struct Undo { Move m; bool flipped = false; std::uint16_t dealFlips = 0, completedCols = 0, completedFlips = 0; std::uint8_t suit[10]; };

template <int NC = 10, int NR = 13>
class Board {
public:
    std::uint8_t card[NC][104];
    std::uint8_t run[NC][104];     // same-suit run length ending at this card
    std::uint8_t breaks[NC][104];  // non-suited adjacencies among face-up cards up to here
    std::int32_t pre[NC][105];     // score of the first i cards
    std::uint64_t hx[NC][105];     // hash of the first i cards
    std::uint8_t len[NC], hidden[NC];
    std::uint8_t dealt = 0, done = 0;
    int stockDeals = 0;
    int total = 0;  // cards of the whole game; 0: not known yet (reduced games)
    const Card* stock = nullptr;
    const EvalTables* tables = nullptr;
    const StageTable* w = nullptr;

    void init(const std::vector<Card>& stk, const EvalTables& t) {
        stock = stk.data(); stockDeals = int(stk.size()) / NC; tables = &t;
        dealt = done = 0; total = NC == 10 && NR == 13 ? 104 : 0;
        for (int c = 0; c < NC; ++c) { len[c] = hidden[c] = 0; pre[c][0] = 0; hx[c][0] = 0; }
        setStage();
    }
    // Card conservation: tableau + stock + NR * completed runs == cards of the game. Checked at every load and save.
    void conserve(const char* where) const {
        int n = (stockDeals - dealt) * NC + NR * done; for (int c = 0; c < NC; ++c) n += len[c];
        if (n != total) [[unlikely]] throw std::logic_error(std::string(where) + ": cards not conserved, " + std::to_string(n) + " instead of " + std::to_string(total));
#ifdef SPIDER_DIAGNOSTIC
        census(where);
#endif
    }
    // For every suit the same number of copies must be missing at every rank, and these numbers add up to the completed runs. Equivalent to: tableau + stock + completed runs of the suit == 2 for every card.
    // At every load and save only with SPIDER_DIAGNOSTIC (CMake option), because it reads all cards; always in position(), parse() and solve().
    void census(const char* where) const {
        if constexpr (NC == 10 && NR == 13) if (total == 104) {
            int n[64] = {}, runs = 0; for (int c = 0; c < NC; ++c) for (int i = 0; i < len[c]; ++i) ++n[card[c][i] & 63];
            for (int i = dealt * NC; i < stockDeals * NC; ++i) ++n[stock[i] & 63];
            for (int u = 0; u < 4; ++u) { const int gone = 2 - n[makeCard(u, NR) & 63]; runs += gone; for (int r = 1; r <= NR; ++r) if (gone < 0 || 2 - n[makeCard(u, r) & 63] != gone) throw std::logic_error(std::string(where) + ": wrong number of " + cardText(makeCard(u, r))); }
            if (runs != done) throw std::logic_error(std::string(where) + ": completed runs do not match the missing cards");
        }
    }
    void load(const Position& p) {
        if constexpr (NC == 10 && NR == 13) p.conserve("Board::load(Position)");
        total = int(p.stock.size()) + NR * int(p.completed.size()); for (auto& c : p.columns) total += int(c.size());
        dealt = std::uint8_t(stockDeals - int(p.stock.size()) / NC); done = std::uint8_t(p.completed.size());
        setStage();
        for (int c = 0; c < NC; ++c) {
            len[c] = 0; hidden[c] = std::uint8_t(p.hidden[c]);
            for (Card k : p.columns[c]) push(c, k);
        }
        conserve("Board::load(Position)");
    }
    void load(const Packed& p) {
        dealt = p.dealt; done = p.done;
        setStage();
        const std::uint8_t* s = p.cards;
        for (int c = 0; c < NC; ++c) {
            len[c] = 0; hidden[c] = p.hidden[c];
            for (int i = 0; i < p.len[c]; ++i) push(c, *s++);
        }
        if (!total) { total = (stockDeals - dealt) * NC + NR * done; for (int c = 0; c < NC; ++c) total += len[c]; }
        conserve("Board::load(Packed)");
    }
    void save(Packed& p) const {
        conserve("Board::save");
        std::memset(&p, 0, sizeof p);
        std::uint8_t* s = p.cards;
        for (int c = 0; c < NC; ++c) {
            std::memcpy(s, card[c], len[c]); s += len[c];
            p.len[c] = len[c]; p.hidden[c] = hidden[c];
        }
        p.dealt = dealt; p.done = done;
    }
    // Once the stock is exhausted the columns are interchangeable; sort them. Never before that.
    void saveCanonical(Packed& p) const {
        if (dealsLeft()) { save(p); return; }
        conserve("Board::saveCanonical");
        int order[NC];
        for (int c = 0; c < NC; ++c) order[c] = c;
        std::sort(order, order + NC, [&](int a, int b) {
            if (len[a] != len[b]) return len[a] > len[b];
            if (hidden[a] != hidden[b]) return hidden[a] > hidden[b];
            return std::memcmp(card[a], card[b], len[a]) < 0;
        });
        std::memset(&p, 0, sizeof p);
        std::uint8_t* s = p.cards;
        for (int i = 0; i < NC; ++i) {
            int c = order[i];
            std::memcpy(s, card[c], len[c]); s += len[c];
            p.len[i] = len[c]; p.hidden[i] = hidden[c];
        }
        p.dealt = dealt; p.done = done;
    }
    Position position() const {
        Position p;
        for (int c = 0; c < NC; ++c) { p.columns.emplace_back(card[c], card[c] + len[c]); p.hidden.push_back(hidden[c]); }
        p.stock.assign(stock + dealt * NC, stock + stockDeals * NC);
        // The board counts completed runs but not their suits; the cards that are left tell them. Order unknown. Without this a search started from here would wait for eight more runs and never see a win.
        p.partial = NC != 10 || NR != 13 || total != 104;
        if constexpr (NC == 10 && NR == 13) if (done) {
            int kings[4] = {2, 2, 2, 2};
            for (int c = 0; c < NC; ++c) for (int i = 0; i < len[c]; ++i) if (rankOf(card[c][i]) == 13) --kings[suitOf(card[c][i])];
            for (Card x : p.stock) if (rankOf(x) == 13) --kings[suitOf(x)];
            for (int u = 0; u < 4; ++u) for (int k = 0; k < kings[u] && int(p.completed.size()) < done; ++k) p.completed.push_back(u);
            while (int(p.completed.size()) < done) p.completed.push_back(0);  // hand-made board
        } else p.completed.assign(done, 0);
        p.conserve("Board::position");
        return p;
    }
    int hiddenTotal() const { int n = 0; for (int c = 0; c < NC; ++c) n += hidden[c]; return n; }
    int dealsLeft() const { return stockDeals - dealt; }
    bool canDeal() const {
        if (!dealsLeft()) return false;
        for (int c = 0; c < NC; ++c) if (!len[c]) return false;
        return true;
    }

    // --- evaluation -------------------------------------------------------------------------
    int contrib(int c, int i, Card k, int& r, int& b) const {  // appended at index i >= hidden
        if (i == hidden[c]) { r = 1; b = 0; return i ? w->onHidden[rankOf(k)] : w->bottom[rankOf(k)]; }
        const Card p = card[c][i - 1];
        return join(p, k, run[c][i - 1], breaks[c][i - 1], r, b);
    }
    int join(Card p, Card k, int pr, int pb, int& r, int& b) const {
        if (p == k + 1) { r = pr + 1; b = pb; return w->same[pr]; }  // same suit, one rank higher
        r = 1; b = pb + 1;
        if (rankOf(p) == rankOf(k) + 1) return w->off + w->offK * pb;
        return w->brk[rankOf(p)][rankOf(k)] + w->brkK * pb;
    }
    std::uint64_t colHash(int c, std::uint64_t h, int hid) const {
        h ^= kZobrist.hidden[hid];
        if (dealsLeft()) h ^= kZobrist.column[c];
        return mix64(h);
    }
    std::uint64_t hash() const {
        std::uint64_t h = dealt;
        for (int c = 0; c < NC; ++c) h += colHash(c, hx[c][len[c]], hidden[c]);
        return h;
    }
    int score() const {
        int s = done * w->done, e = 0;
        Card top[NC], base[NC];
        for (int c = 0; c < NC; ++c) {
            s += pre[c][len[c]] + w->hidden[hidden[c]];
            if (!len[c]) { ++e; top[c] = 0; base[c] = 0; } else { top[c] = card[c][len[c] - 1]; base[c] = Card(top[c] + run[c][len[c] - 1] - 1); }
        }
        return s + w->empty[e] + mobility(top, base);
    }
    int mobility(const Card* top, const Card* base) const {
        std::uint64_t tops = 0; std::uint32_t ranks = 0;
        for (int c = 0; c < NC; ++c) if (top[c]) { tops |= 1ull << top[c]; ranks |= 1u << rankOf(top[c]); }
        int s = std::popcount(ranks) * w->distinct;
        for (int c = 0; c < NC; ++c) if (base[c] && rankOf(base[c]) < NR) {
            if (tops >> (base[c] + 1) & 1) s += w->mobSame;
            else if (ranks >> (rankOf(base[c]) + 1) & 1) s += w->mobOff;
        }
        return s;
    }
    bool completes(Move m) const {
        if (!len[m.to]) return false;
        const Card t = card[m.to][len[m.to] - 1], b = card[m.from][len[m.from] - m.n];
        return t == b + 1 && run[m.to][len[m.to] - 1] + m.n == NR;
    }
    // Score and hash of the position after m without modifying the board. m must not be a deal
    // and must not complete a sequence.
    struct Cached { int cardSum = 0; std::uint64_t hash = 0; int empties = 0; std::uint64_t ch[NC]; Card top[NC], base[NC]; };
    void cache(Cached& k) const {
        k.cardSum = done * w->done; k.empties = 0; k.hash = dealt;
        for (int c = 0; c < NC; ++c) {
            k.cardSum += pre[c][len[c]] + w->hidden[hidden[c]];
            k.hash += k.ch[c] = colHash(c, hx[c][len[c]], hidden[c]);
            if (!len[c]) { ++k.empties; k.top[c] = k.base[c] = 0; }
            else { k.top[c] = card[c][len[c] - 1]; k.base[c] = Card(k.top[c] + run[c][len[c] - 1] - 1); }
        }
    }
    void child(Cached& k, Move m, int& score, std::uint64_t& h) const { score = childScore(k, m); h = childHash(k, m); }
    int childScore(Cached& k, Move m) const {
        const int f = m.from, t = m.to, lf = len[f] - m.n, lt = len[t];
        int s = k.cardSum - pre[f][len[f]] - w->hidden[hidden[f]] + pre[f][lf], e = k.empties;
        int hid = hidden[f];
        const Card ot = k.top[f], ob = k.base[f], dt = k.top[t], db = k.base[t];
        if (lf == 0) { ++e; k.top[f] = k.base[f] = 0; }
        else {
            k.top[f] = card[f][lf - 1];
            if (lf == hid) { --hid; s += hid ? w->onHidden[rankOf(k.top[f])] : w->bottom[rankOf(k.top[f])]; k.base[f] = k.top[f]; }
            else k.base[f] = Card(k.top[f] + run[f][lf - 1] - 1);
        }
        s += w->hidden[hid];
        const Card* mv = card[f] + lf;
        int r, b;
        if (!lt) { --e; s += w->bottom[rankOf(mv[0])]; r = 1; } else s += join(dt, mv[0], run[t][lt - 1], breaks[t][lt - 1], r, b);
        for (int i = 1; i < m.n; ++i) s += w->same[r++];
        k.top[t] = mv[m.n - 1]; k.base[t] = Card(k.top[t] + r - 1);
        s += w->empty[e] + mobility(k.top, k.base);
        k.top[f] = ot; k.base[f] = ob; k.top[t] = dt; k.base[t] = db;
        return s;
    }
    std::uint64_t childHash(const Cached& k, Move m) const {
        const int f = m.from, t = m.to, lf = len[f] - m.n, lt = len[t];
        std::uint64_t ht = hx[t][lt];
        for (int i = 0; i < m.n; ++i) ht ^= kZobrist.card[lt + i][card[f][lf + i]];
        return k.hash - k.ch[f] - k.ch[t] + colHash(f, hx[f][lf], hidden[f] - (lf && lf == hidden[f])) + colHash(t, ht, hidden[t]);
    }

    // --- moves ------------------------------------------------------------------------------
    // all=true lists every legal move. all=false drops moves that only permute columns and all
    // but one of several empty destinations (heuristic searches only, since with stock left the
    // identity of a column matters).
    int moves(Move* out, bool all) const {
        int n = 0;
        for (int f = 0; f < NC; ++f) {
            if (!len[f]) continue;
            const int L = run[f][len[f] - 1], tr = rankOf(card[f][len[f] - 1]);
            bool emptyUsed = false;
            for (int t = 0; t < NC; ++t) {
                if (t == f) continue;
                if (!len[t]) {
                    if (!all && emptyUsed) continue;
                    emptyUsed = true;
                    for (int k = 1; k <= L; ++k) {
                        if (!all && k == len[f]) continue;
                        out[n++] = {std::uint8_t(f), std::uint8_t(t), std::uint8_t(k)};
                    }
                } else {
                    const int k = rankOf(card[t][len[t] - 1]) - tr;
                    if (k >= 1 && k <= L) out[n++] = {std::uint8_t(f), std::uint8_t(t), std::uint8_t(k)};
                }
            }
        }
        return n;  // deals are handled by the caller through canDeal()
    }
    static constexpr int kMaxMoves = NC * NC * NR;

    void make(Move m, Undo& u) {
        u.m = m; u.flipped = false; u.dealFlips = u.completedCols = u.completedFlips = 0;
        if (m.isDeal()) {
            const Card* s = stock + dealt * NC;
            ++dealt;
            setStage();
            rescore();
            for (int c = 0; c < NC; ++c) push(c, s[c]);
            for (int c = 0; c < NC; ++c) finish(c, u);
            return;
        }
        const int lf = len[m.from] - m.n;
        for (int i = 0; i < m.n; ++i) push(m.to, card[m.from][lf + i]);
        len[m.from] = std::uint8_t(lf);
        u.flipped = flip(m.from);
        finish(m.to, u);
    }
    void unmake(const Undo& u) {
        for (int c = 0; c < NC; ++c) if (u.completedCols >> c & 1) {
            if (u.completedFlips >> c & 1) unflip(c);
            for (int r = NR; r >= 1; --r) push(c, makeCard(u.suit[c], r));
            --done;
        }
        if (u.m.isDeal()) {
            for (int c = 0; c < NC; ++c) --len[c];
            --dealt;
            setStage();
            rescore();
            return;
        }
        if (u.flipped) unflip(u.m.from);
        len[u.m.to] = std::uint8_t(len[u.m.to] - u.m.n);
        for (int i = 0; i < u.m.n; ++i) push(u.m.from, card[u.m.to][len[u.m.to] + i]);
    }
    void rescore() {
        for (int c = 0; c < NC; ++c) { int n = len[c]; len[c] = 0; for (int i = 0; i < n; ++i) push(c, card[c][i]); }
    }

private:
    void setStage() { w = &(*tables)[std::max(0, 5 - dealsLeft())]; }
    void push(int c, Card k) {
        const int i = len[c]++;
        card[c][i] = k;
        hx[c][i + 1] = hx[c][i] ^ kZobrist.card[i][k];
        if (i < hidden[c]) { pre[c][i + 1] = 0; run[c][i] = breaks[c][i] = 0; return; }
        int r, b;
        pre[c][i + 1] = pre[c][i] + contrib(c, i, k, r, b);
        run[c][i] = std::uint8_t(r); breaks[c][i] = std::uint8_t(b);
    }
    bool flip(int c) {
        if (!len[c] || len[c] != hidden[c]) return false;
        --hidden[c]; --len[c];
        push(c, card[c][len[c]]);
        return true;
    }
    void unflip(int c) { ++hidden[c]; --len[c]; push(c, card[c][len[c]]); }
    void finish(int c, Undo& u) {
        if (len[c] && run[c][len[c] - 1] == NR) {
            u.completedCols |= std::uint16_t(1 << c);
            u.suit[c] = std::uint8_t(suitOf(card[c][len[c] - 1]));
            len[c] = std::uint8_t(len[c] - NR);
            ++done;
            if (flip(c)) u.completedFlips |= std::uint16_t(1 << c);
        }
    }
};
}  // namespace spider
