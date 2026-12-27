// Sound test that a position can never empty a column nor complete a run, hence is lost.
// The argument is in docs/proofs.md. Works on any position; false means "no conclusion".
#pragma once
#include <cstdint>
#include "spider/card.hpp"
#ifndef SPIDER_HD
#ifdef __HIP__
#define SPIDER_HD __host__ __device__
#else
#define SPIDER_HD
#endif
#endif
namespace spider {
template <int NC, int NR, int CAP = 112>  // CAP: most cards a column can hold after all deals
SPIDER_HD bool provablyStuck(const Card* const* column, const int* length, const Card* stock, int rows, bool (*movable)[CAP] = nullptr, int* firstStage = nullptr, const std::uint8_t* hidden = nullptr) {  // hidden: face-down cards per column; if given, the order rule (docs/proofs.md) is used too
    Card card[NC][CAP];
    bool own[NC][CAP] = {};
    auto moved = movable ? movable : own;  // moved[c][i]: stack card i of column c may have left its place
    int n[NC];
    std::uint32_t suitRanks[4] = {}, movedRanks = 0;
    for (int c = 0; c < NC; ++c) {
        if (!length[c]) return false;
        n[c] = length[c];
        for (int i = 0; i < n[c]; ++i) card[c][i] = column[c][i];
    }
    for (int stage = 0; stage <= rows; ++stage) {
        if (firstStage) *firstStage = stage;  // if the rule is inconclusive: no event before this many further rows
        if (stage) for (int c = 0; c < NC; ++c) card[c][n[c]++] = stock[(stage - 1) * NC + c];
        // Can unmoved card `a` (stack index ia) lie in a suited run above unmoved card x?
        auto rides = [&](int c, int ia, int ix, Card x) {
            const Card a = card[c][ia];
            if (hidden && ia < length[c] && ix < hidden[c]) return false;  // order rule: x is turned up only after a has left
            if (suitOf(a) != suitOf(x) || rankOf(a) >= rankOf(x)) return false;
            if (rankOf(a) == rankOf(x) - 1) return true;
            if (ia < length[c]) return false;  // already lying directly on x
            const std::uint32_t gap = (1u << rankOf(x)) - (2u << rankOf(a));
            return (suitRanks[suitOf(x)] & gap) == gap;
        };
        for (bool changed = true; changed;) {
            changed = false;
            std::uint32_t avail = movedRanks;
            for (int c = 0; c < NC; ++c) for (int i = n[c] - 1; i >= 0; --i) if (!moved[c][i]) { avail |= 1u << rankOf(card[c][i]); break; }
            for (int c = 0; c < NC; ++c) {
                int above = -1, lowest = 0;
                for (int i = n[c] - 1; i >= 0; --i) {
                    if (moved[c][i]) continue;
                    const Card x = card[c][i];
                    if (above >= 0 && !rides(c, above, i, x)) break;
                    if (above < 0) lowest = rankOf(x);
                    if (rankOf(x) == NR) {  // a king stays put, but a run might be completed on it
                        const std::uint32_t need = (1u << lowest) - 2;
                        if ((suitRanks[suitOf(x)] & need) == need) return false;
                        break;
                    }
                    if (avail >> (rankOf(x) + 1) & 1) {
                        for (int j = i; j < n[c]; ++j) if (!moved[c][j]) {
                            moved[c][j] = true;
                            suitRanks[suitOf(card[c][j])] |= 1u << rankOf(card[c][j]);
                            movedRanks |= 1u << rankOf(card[c][j]);
                        }
                        changed = true;
                        above = -1;
                        continue;
                    }
                    above = i;
                }
            }
        }
        for (int c = 0; c < NC; ++c) {
            bool all = true;
            for (int i = 0; i < n[c]; ++i) all = all && moved[c][i];
            if (all) return false;
        }
    }
    return true;
}
}  // namespace spider
