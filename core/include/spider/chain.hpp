// Chain proof: a refinement of the capacity proof that remembers which moved cards are buried under stock cards.
// Exhausts an abstraction of all play up to the first emptied column or completed run. See docs/proofs.md.
//
// Before that event each moved card lies in a chain base > R-1 > R-2 > ... on an unmoved base card of rank R. Bases are the lowest
// uncovered unmoved tableau card of each column and every dealt stock card that has not moved. Only the last base of a column is active;
// the chains of the others are frozen until the stock cards above them move. The abstraction keeps the unmoved cards and the
// lengths of frozen chains, forgets suits inside chains, and lets active chains be rearranged freely.
#pragma once
#include <array>
#include <unordered_set>
#include <vector>
#include "spider/card.hpp"
namespace spider {
struct ChainProof { bool unwinnable = false, limit = false; std::size_t states = 0; int stage = 0; };  // stage: deepest stock stage reached

template <int NC, int NR>
struct ChainState {
    // per column: bits 0-6 unmoved tableau cards, 7-11 unmoved stock cards by deal, 12-31 frozen chain length on tableau, stock 1..4
    std::array<std::uint32_t, NC> col{};
    std::uint32_t stage = 0;
    bool operator==(const ChainState&) const = default;
};
struct ChainHash {
    template <class S> std::size_t operator()(const S& k) const {
        std::uint64_t h = k.stage;
        for (auto c : k.col) h = (h ^ c) * 0x9e3779b97f4a7c15ull, h ^= h >> 29;
        return h;
    }
};

template <int NC, int NR>
ChainProof chainProof(const Card* const* column, const int* length, const Card* stock, int rows, std::size_t maxStates) {
    using S = ChainState<NC, NR>;
    ChainProof out;
    S s0;
    for (int c = 0; c < NC; ++c) { if (!length[c] || length[c] > 127) return out; s0.col[c] = std::uint32_t(length[c]); }
    std::unordered_set<S, ChainHash> seen{s0};
    std::vector<S> todo{s0};
    const auto stockCard = [&](int deal, int c) { return stock[deal * NC + c]; };
    while (!todo.empty()) {
        const S k = todo.back();
        todo.pop_back();
        out.states = seen.size();
        if (int(k.stage) > out.stage) out.stage = int(k.stage);
        if (out.states > maxStates) { out.limit = true; return out; }
        const int stage = int(k.stage);
        int act[NR + 2] = {}, base[NR + 2] = {}, baseRank[NC], last[NC];  // active moved cards and active bases by rank
        std::uint32_t suited[4] = {};
        for (int c = 0; c < NC; ++c) {
            const int t = k.col[c] & 127;
            const auto gone = [&](Card x) { ++act[rankOf(x)]; suited[suitOf(x)] |= 1u << rankOf(x); };
            for (int i = t; i < length[c]; ++i) gone(column[c][i]);
            last[c] = -1;
            int rank = rankOf(column[c][t - 1]);
            for (int q = 0; q < stage; ++q) {
                if (!(k.col[c] >> (7 + q) & 1)) { gone(stockCard(q, c)); continue; }
                const int len = k.col[c] >> (12 + 4 * (last[c] + 1)) & 15;  // chain frozen under this stock card
                for (int r = rank - len; r < rank; ++r) --act[r];
                last[c] = q; rank = rankOf(stockCard(q, c));
            }
            baseRank[c] = rank; ++base[rank];
        }
        const auto push = [&](const S& n) { if (seen.insert(n).second) todo.push_back(n); };
        for (int c = 0; c < NC; ++c) {
            // A run completed on a king: the unmoved cards above it, if any, continue the run; all others have moved.
            const int t = k.col[c] & 127;
            const auto release = [&](S n, int q) {  // stock card q leaves: the segment under it becomes active again
                int prev = -1;
                for (int j = 0; j < q; ++j) if (n.col[c] >> (7 + j) & 1) prev = j;
                n.col[c] &= ~(1u << (7 + q));
                n.col[c] &= ~(15u << (12 + 4 * (prev + 1)));
                return n;
            };
            if (last[c] >= 0) {
                const int q = last[c];
                const Card x = stockCard(q, c);
                const int r = rankOf(x);
                if (r == NR) { if ((suited[suitOf(x)] & ((1u << NR) - 2)) == (1u << NR) - 2) return out; continue; }
                int prev = -1;
                for (int j = 0; j < q; ++j) if (k.col[c] >> (7 + j) & 1) prev = j;
                const int under = (prev < 0 ? rankOf(column[c][t - 1]) : rankOf(stockCard(prev, c))) - int(k.col[c] >> (12 + 4 * (prev + 1)) & 15);
                const bool emptied = act[r - 1] <= act[r] + base[r] - 1 || r == 1 || (suited[suitOf(x)] >> (r - 1) & 1);
                // Dealt onto the next rank, it is already in place as a member of the chain below.
                if (under == r + 1 || (emptied && act[r] + 1 <= act[r + 1] + base[r + 1])) push(release(k, q));
                continue;
            }
            int low = 0;
            for (int i = t - 1; i >= 0; --i) {  // the travelling group: suited unmoved cards on top of the tableau part
                const Card x = column[c][i];
                if (i < t - 1 && column[c][i + 1] + 1 != x) break;
                if (i < t - 1 && suitOf(column[c][i + 1]) != suitOf(x)) break;
                if (i == t - 1) low = rankOf(x);
                const int r = rankOf(x);
                if (r == NR) { const std::uint32_t need = (1u << low) - 2; if ((suited[suitOf(x)] & need) == need) return out; break; }
                if (low > 1 && !(suited[suitOf(x)] >> (low - 1) & 1) && act[low - 1] > act[low] + base[low] - 1) continue;
                if (act[r] + 1 > act[r + 1] + base[r + 1]) continue;
                if (i == 0) return out;  // the column could be emptied
                S n = k;
                n.col[c] -= std::uint32_t(t - i);
                push(n);
            }
        }
        if (stage < rows) {  // deal: every way the active chains can lie at that moment
            S n = k;
            ++n.stage;
            int lens[NC] = {};
            const auto rec = [&](auto&& self, int r) -> bool {  // decide which chains ending at rank r + 1 continue with rank r
                if (r == 0) {
                    S m = n;
                    for (int c = 0; c < NC; ++c) m.col[c] |= std::uint32_t(lens[c]) << (12 + 4 * (last[c] + 1)) | 1u << (7 + stage);
                    push(m);
                    return seen.size() <= maxStates;
                }
                int ends[NC], ne = 0;
                for (int c = 0; c < NC; ++c) if (baseRank[c] - lens[c] == r + 1) ends[ne++] = c;
                if (act[r] > ne) return true;
                for (std::uint32_t pick = 0; pick < 1u << ne; ++pick) {
                    if (__builtin_popcount(pick) != act[r]) continue;
                    for (int j = 0; j < ne; ++j) lens[ends[j]] += pick >> j & 1;
                    const bool go = self(self, r - 1);
                    for (int j = 0; j < ne; ++j) lens[ends[j]] -= pick >> j & 1;
                    if (!go) return false;
                }
                return true;
            };
            if (!rec(rec, NR - 1)) { out.limit = true; out.states = seen.size(); return out; }
        }
    }
    out.unwinnable = true;
    out.states = seen.size();
    return out;
}
}  // namespace spider
