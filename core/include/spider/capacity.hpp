// Capacity proof: exhausts an abstraction of all play from a position up to the first emptied column or
// completed run. See docs/proofs.md. States are compared exactly.
#pragma once
#include <array>
#include <unordered_set>
#include <vector>
#include "spider/card.hpp"
namespace spider {
struct CapacityProof { bool unwinnable = false; std::size_t states = 0; };

template <int NC, int NR>
CapacityProof capacityProof(const Card* const* column, const int* length, const Card* stock, int rows, std::size_t maxStates) {
    struct Key {  // per column: low byte = cards of the column never moved; high byte = stock cards dealt and never moved, by deal
        std::array<std::uint16_t, NC> col;
        std::uint16_t stage;
        bool operator==(const Key&) const = default;
    };
    struct Hash {
        std::size_t operator()(const Key& k) const {
            std::uint64_t h = k.stage;
            for (auto c : k.col) h = (h ^ c) * 0x9e3779b97f4a7c15ull, h ^= h >> 29;
            return h;
        }
    };
    CapacityProof out;
    Key s{};
    for (int c = 0; c < NC; ++c) { if (!length[c]) return out; s.col[c] = std::uint16_t(length[c]); }
    std::unordered_set<Key, Hash> seen{s};
    std::vector<Key> todo{s};
    const auto stockCard = [&](int deal, int c) { return stock[deal * NC + c]; };
    while (!todo.empty()) {
        const Key k = todo.back();
        todo.pop_back();
        int moved[NR + 2] = {}, avail[NR + 2] = {};
        std::uint32_t suited[4] = {};
        const auto gone = [&](Card x) { ++moved[rankOf(x)]; ++avail[rankOf(x)]; suited[suitOf(x)] |= 1u << rankOf(x); };
        for (int c = 0; c < NC; ++c) {
            const int t = k.col[c] & 255;
            for (int i = t; i < length[c]; ++i) gone(column[c][i]);
            ++avail[rankOf(column[c][t - 1])];  // exposed; t >= 1 because an emptied column ends the search
            for (int q = 0; q < k.stage; ++q) if (k.col[c] >> (8 + q) & 1) ++avail[rankOf(stockCard(q, c))]; else gone(stockCard(q, c));
        }
        // Every moved card rests on its own exposed card of the next rank.
        bool legal = true;
        for (int r = 1; r < NR; ++r) legal = legal && moved[r] <= avail[r + 1];
        if (!legal) continue;
        out.states = seen.size();
        if (out.states > maxStates) return out;
        const auto push = [&](const Key& n) { if (seen.insert(n).second) todo.push_back(n); };
        if (k.stage < rows) {
            Key n = k;
            for (auto& c : n.col) c |= std::uint16_t(256 << k.stage);
            ++n.stage;
            push(n);
        }
        for (int c = 0; c < NC; ++c) {
            Key nx = k;
            int q = k.stage - 1, t = k.col[c] & 255;
            Card above = 0;
            bool aboveStock = false;
            int low = 0;
            while (true) {  // extend the travelling group downwards one unmoved card at a time
                while (q >= 0 && !(k.col[c] >> (8 + q) & 1)) --q;
                const bool isStock = q >= 0;
                if (!isStock && t == 0) break;
                const Card x = isStock ? stockCard(q, c) : column[c][t - 1];
                if (above) {
                    if (suitOf(above) != suitOf(x) || rankOf(above) >= rankOf(x)) break;
                    if (rankOf(above) != rankOf(x) - 1) {
                        if (!aboveStock) break;
                        const std::uint32_t gap = (1u << rankOf(x)) - (2u << rankOf(above));
                        if ((suited[suitOf(x)] & gap) != gap) break;
                    }
                } else low = rankOf(x);
                if (isStock) { nx.col[c] &= std::uint16_t(~(256 << q)); --q; } else { --nx.col[c]; --t; }
                above = x; aboveStock = isStock;
                if (rankOf(x) == NR) {
                    const std::uint32_t need = (1u << low) - 2;
                    if ((suited[suitOf(x)] & need) == need) return out;  // a run could be completed here
                    break;
                }
                // Cards resting on the group's lowest card must first find other places, unless one may travel along.
                if (low > 1 && !(suited[suitOf(x)] >> (low - 1) & 1) && moved[low - 1] > avail[low] - 1) continue;
                if (moved[rankOf(x)] + 1 > avail[rankOf(x) + 1]) continue;
                if (!(nx.col[c] & 255)) return out;  // the column could be emptied
                push(nx);
            }
        }
    }
    out.unwinnable = true;
    out.states = seen.size();
    return out;
}
}  // namespace spider
