#include <array>
#include "spider/search.hpp"
namespace spider {
StructuralProof proveStructurally(const Deck& d) {
    // M over-approximates the cards that can ever leave their original place while no column
    // has been emptied and no sequence completed.
    std::array<bool, 104> m{};
    StructuralProof out;
    for (int stage = 0; stage <= 5; ++stage) {
        std::array<std::array<int, 11>, 10> st;
        std::array<int, 10> n{};
        for (int i = 0; i < 54 + 10 * stage; ++i) { int c = i < 54 ? i % 10 : (i - 54) % 10; st[c][n[c]++] = i; }
        // Can everything above stack position i that has never moved form one suited run on top of card i?
        // Tableau cards were dealt directly on their neighbour, so they must already be consecutive.
        // Under a stock card, missing ranks may have been filled in by cards of M.
        auto suitRanks = [&](int suit) { std::uint32_t r = 0; for (int x = 0; x < 104; ++x) if (m[x] && suitOf(d[x]) == suit) r |= 1u << rankOf(d[x]); return r; };
        auto rides = [&](int c, int i, int* lowest) {
            const int suit = suitOf(d[st[c][i]]);
            int last = rankOf(d[st[c][i]]);
            std::uint32_t fill = 0;
            bool haveFill = false;
            for (int j = i + 1; j < n[c]; ++j) {
                const int id = st[c][j];
                if (m[id]) continue;
                const int r = rankOf(d[id]);
                if (suitOf(d[id]) != suit || r >= last) return false;
                if (r != last - 1) {
                    if (id < 54) return false;
                    if (!haveFill) { fill = suitRanks(suit); haveFill = true; }
                    for (int q = r + 1; q < last; ++q) if (!(fill >> q & 1)) return false;
                }
                last = r;
            }
            if (lowest) *lowest = last;
            return true;
        };
        bool changed = true;
        while (changed) {
            changed = false;
            std::uint32_t avail = 0;  // ranks usable as a destination
            for (int c = 0; c < 10; ++c) {
                bool clear = true;
                for (int i = n[c] - 1; i >= 0; --i) {
                    if (m[st[c][i]]) { avail |= 1u << rankOf(d[st[c][i]]); continue; }
                    if (clear) avail |= 1u << rankOf(d[st[c][i]]);
                    clear = false;
                }
            }
            for (int c = 0; c < 10; ++c)
                for (int i = n[c] - 1; i >= 0; --i) {
                    const int id = st[c][i];
                    if (m[id]) continue;
                    if ((avail >> (rankOf(d[id]) + 1) & 1) && rides(c, i, nullptr)) {
                        for (int j = i; j < n[c]; ++j) m[st[c][j]] = true;
                        changed = true;
                    }
                }
        }
        for (int c = 0; c < 10; ++c) {
            bool empties = true;
            for (int i = 0; i < n[c]; ++i) empties = empties && m[st[c][i]];
            if (empties) return out;
            for (int i = 0; i < n[c]; ++i) {  // could a sequence be completed on the king at i?
                const Card k = d[st[c][i]];
                if (rankOf(k) != 13) continue;
                int low = 13;
                if (!rides(c, i, &low)) continue;
                const std::uint32_t need = (1u << low) - 2;  // ranks 1..low-1 must come from cards that can move
                if ((suitRanks(suitOf(k)) & need) == need) return out;
            }
        }
    }
    out.unwinnable = true;
    for (int i = 0; i < 104; ++i) if (m[i]) out.movable.push_back(i);
    return out;
}
}  // namespace spider
