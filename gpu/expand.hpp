// Device-side expansion and scoring of packed states. Mirrors Board::cache/childScore/childHash
// without prefix arrays: each column is summarised in a few registers.
#pragma once
#include <hip/hip_runtime.h>
#include <cstdint>
#include "spider/weights.hpp"
namespace gpu {
using u8 = std::uint8_t; using u32 = std::uint32_t; using u64 = std::uint64_t;
struct State { u8 cards[104], len[10], hidden[10], dealt, done, pad[2]; };
struct Tables { spider::StageTable w[6]; u64 card[104][64], hidden[8], column[10]; };

__host__ __device__ inline u64 mix64(u64 x) {
    x ^= x >> 32; x *= 0xd6e8feb86659fd93ull; x ^= x >> 32; x *= 0xd6e8feb86659fd93ull; x ^= x >> 32;
    return x;
}
struct Col {
    u64 h;       // xor of card keys
    int p, pb;   // score of all cards; score of the cards beneath the top run
    u8 off, len, hid, run, brk, runB, brkB, top;  // *B: values at the card beneath the top run
};
struct View { Col c[10]; int cardSum, empties; u64 hash; bool dealsLeft; };

__device__ inline int join(const spider::StageTable& w, int p, int k, int pr, int pb, int& r, int& b) {
    if (p == k + 1) { r = pr + 1; b = pb; return w.same[pr]; }
    r = 1; b = pb + 1;
    if ((p & 15) == (k & 15) + 1) return w.off + w.offK * pb;
    return w.brk[p & 15][k & 15] + w.brkK * pb;
}
__device__ inline u64 colHash(const Tables& t, const View& v, int c, u64 h, int hid) {
    h ^= t.hidden[hid];
    if (v.dealsLeft) h ^= t.column[c];
    return mix64(h);
}
__device__ inline void view(const Tables& t, const State& s, View& v) {
    const auto& w = t.w[s.dealt];
    int off = 0;
    v.cardSum = s.done * w.done; v.empties = 0; v.hash = s.dealt; v.dealsLeft = s.dealt < 5;
    for (int c = 0; c < 10; ++c) {
        Col& k = v.c[c];
        const int n = s.len[c], hid = s.hidden[c];
        k.off = u8(off); k.len = u8(n); k.hid = u8(hid);
        u64 h = 0; int p = 0, pb = 0, r = 0, b = 0, rB = 0, bB = 0, prev = 0;
        for (int i = 0; i < n; ++i) {
            const int x = s.cards[off + i];
            h ^= t.card[i][x];
            if (i == hid) { p = i ? w.onHidden[x & 15] : w.bottom[x & 15]; r = 1; b = 0; pb = 0; rB = bB = 0; }
            else if (i > hid) {
                int nr, nb; const int before = p, r0 = r, b0 = b;
                p += join(w, prev, x, r, b, nr, nb);
                if (nr == 1) { pb = before; rB = r0; bB = b0; }
                r = nr; b = nb;
            }
            prev = x;
        }
        k.h = h; k.p = p; k.pb = pb; k.run = u8(r); k.brk = u8(b); k.runB = u8(rB); k.brkB = u8(bB); k.top = u8(n ? prev : 0);
        v.cardSum += p + w.hidden[hid];
        v.hash += colHash(t, v, c, h, hid);
        v.empties += !n;
        off += n;
    }
}
__device__ inline int mobility(const spider::StageTable& w, const u8* top, const u8* base) {
    u64 tops = 0; u32 ranks = 0;
    for (int c = 0; c < 10; ++c) if (top[c]) { tops |= 1ull << top[c]; ranks |= 1u << (top[c] & 15); }
    int s = __builtin_popcount(ranks) * w.distinct;
    for (int c = 0; c < 10; ++c) if (base[c] && (base[c] & 15) < 13) {
        if (tops >> (base[c] + 1) & 1) s += w.mobSame;
        else if (ranks >> ((base[c] & 15) + 1) & 1) s += w.mobOff;
    }
    return s;
}
// Score of the child reached by moving n cards f->t. Not valid for completing moves.
__device__ inline int childScore(const Tables& t, const State& s, const View& v, u8* top, u8* base, int f, int d, int n) {
    const auto& w = t.w[s.dealt];
    const Col &F = v.c[f], &D = v.c[d];
    const int lf = F.len - n, x0 = s.cards[F.off + lf];
    int pf, runF;
    if (n < F.run) { pf = F.p; for (int j = F.run - n; j < F.run; ++j) pf -= w.same[j]; runF = F.run - n; }
    else { pf = F.pb; runF = F.runB; }
    int sc = v.cardSum - F.p - w.hidden[F.hid] + pf, e = v.empties, hid = F.hid;
    const u8 ot = top[f], ob = base[f], dt = top[d], db = base[d];
    if (!lf) { ++e; top[f] = base[f] = 0; }
    else {
        const int y = s.cards[F.off + lf - 1];
        top[f] = u8(y);
        if (lf == hid) { --hid; sc += hid ? w.onHidden[y & 15] : w.bottom[y & 15]; base[f] = u8(y); }
        else base[f] = u8(y + runF - 1);
    }
    sc += w.hidden[hid];
    int r, b;
    if (!D.len) { --e; sc += w.bottom[x0 & 15]; r = 1; } else sc += join(w, dt, x0, D.run, D.brk, r, b);
    for (int i = 1; i < n; ++i) sc += w.same[r++];
    top[d] = u8(x0 - n + 1); base[d] = u8(top[d] + r - 1);
    sc += w.empty[e] + mobility(w, top, base);
    top[f] = ot; base[f] = ob; top[d] = dt; base[d] = db;
    return sc;
}
__device__ inline u64 childHash(const Tables& t, const State& s, const View& v, int f, int d, int n) {
    const Col &F = v.c[f], &D = v.c[d];
    const int lf = F.len - n;
    u64 hf = F.h, hd = D.h;
    for (int i = 0; i < n; ++i) { const int x = s.cards[F.off + lf + i]; hf ^= t.card[lf + i][x]; hd ^= t.card[D.len + i][x]; }
    return v.hash - colHash(t, v, f, F.h, F.hid) - colHash(t, v, d, D.h, D.hid) + colHash(t, v, f, hf, F.hid - (lf && lf == F.hid)) + colHash(t, v, d, hd, D.hid);
}
}  // namespace gpu
