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
                    bool lift = true;  // everything above has moved, or could travel along with this card
                    for (int j = i + 1; j < n[c] && lift; ++j) {
                        const Card a = d[st[c][j]];
                        lift = m[st[c][j]] || (suitOf(a) == suitOf(d[id]) && rankOf(a) < rankOf(d[id]));
                    }
                    if (lift && avail >> (rankOf(d[id]) + 1) & 1) {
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
                std::uint32_t have = 0;
                bool open = true;
                for (int j = i + 1; j < n[c]; ++j) {
                    const Card a = d[st[c][j]];
                    if (suitOf(a) == suitOf(k) && rankOf(a) < 13) have |= 1u << rankOf(a);
                    else if (!m[st[c][j]]) open = false;
                }
                if (!open) continue;
                for (int x = 0; x < 104; ++x) if (m[x] && suitOf(d[x]) == suitOf(k)) have |= 1u << rankOf(d[x]);
                if ((have & 0x1ffe) == 0x1ffe) return out;
            }
        }
    }
    out.unwinnable = true;
    for (int i = 0; i < 104; ++i) if (m[i]) out.movable.push_back(i);
    return out;
}
}  // namespace spider
