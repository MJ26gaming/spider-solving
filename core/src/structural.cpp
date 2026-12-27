#include "spider/search.hpp"
#include "spider/stuck.hpp"
namespace spider {
StructuralProof proveStructurally(const Deck& d) {
    Card col[10][6];
    const Card* p[10];
    int n[10];
    for (int c = 0; c < 10; ++c) { p[c] = col[c]; n[c] = c < 4 ? 6 : 5; }
    for (int i = 0; i < 54; ++i) col[i % 10][i / 10] = d[i];
    bool moved[10][112] = {};
    StructuralProof out;
    out.unwinnable = provablyStuck<10, 13>(p, n, d.data() + 54, 5, moved);
    if (out.unwinnable) for (int i = 0; i < 104; ++i) {
        const int c = i < 54 ? i % 10 : (i - 54) % 10, k = i < 54 ? i / 10 : n[c] + (i - 54) / 10;
        if (moved[c][k]) out.movable.push_back(i);
    }
    return out;
}
}  // namespace spider
