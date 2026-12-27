// Batched GPU beam search. Many deals ("slots") advance together; frontiers, candidates and the
// back-pointer log are globally compacted, so slots at different depths or stages share one dispatch.
// Same algorithm as the CPU beam except that top-W selection uses score histograms (ties and
// near-ties within one bin are kept in arrival order), so results are not bit-identical run to run.
// Input: "<id> <deck>" lines on stdin. Output: the JSON lines of `spider worker`, CPU-verified.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "expand.hpp"
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/search.hpp"
#include "spider/verifier.hpp"
using namespace gpu;
#define CHECK(x) do { hipError_t e_ = (x); if (e_ != hipSuccess) { std::fprintf(stderr, "HIP error %s at line %d\n", hipGetErrorString(e_), __LINE__); std::exit(3); } } while (0)

constexpr int BINS = 8192, MAXPATH = 1024;
constexpr u32 NONE = ~0u;
constexpr int NC_ = 9;  // number of counters
struct Cand { u64 hash; int bin; u32 parent; u32 move; u32 pad; };
struct Node { u32 parent, move; };
struct Slot {
    u8 stock[50]; u8 stage, pad;    // frontier states whose dealt count differs from stage are stale
    u32 active;                    // expanding
    int candCut, candQuota;        // bins above candCut are kept, plus candQuota from the cut bin
    int poolCut, poolQuota;
    u32 poolCount, poolSide;       // entries used and which of the two buffers holds them
    int poolBest, endBest;         // best bins seen
    u32 frontier;                  // states produced for the next level
    u32 winParent, winMove, won;
    u32 done;                      // most sequences completed
};
struct Dev {  // passed by value to kernels
    const Tables* t; Slot* slot;
    State *cur, *next; u32 *curNode, *nextNode; u32 *curSlot, *nextSlot;
    Cand* cand; u32* counters;     // 0 cand, 1 next frontier, 2 children, 3 candidate overflow, 4 frontier overflow, 5 pool overflow, 6 clamped high, 7 crowded table, 8 states that break card conservation
    u32 *candHist, *poolHist;
    u64 *tmp, *perm; u32 tmpMask, permMask;
    State* pool[2]; u32* poolNode[2]; int* poolBin[2]; u32 poolCap;
    Node* node; u32 nodeBase, frontierCap, candCap;
    int binLo, binShift, W, census;
};

// Scores above the top bin would lose their order, so they are counted; bin 0 only holds hopeless states.
__device__ inline int binOf(const Dev& d, int s) {
    const int b = (s - d.binLo) >> d.binShift;
    if (b >= BINS) { atomicAdd(&d.counters[6], 1u); return BINS - 1; }
    return b < 0 ? 0 : b;
}
__device__ inline bool contains(const u64* tab, u32 mask, u64 h) {
    for (u32 i = u32(h) & mask, k = 0; k < 64; ++k, i = (i + 1) & mask) { const u64 v = tab[i]; if (v == h) return true; if (!v) return false; }
    return false;
}
__device__ inline bool insert(u64* tab, u32 mask, u64 h, u32* crowded) {
    for (u32 i = u32(h) & mask, k = 0; k < 64; ++k, i = (i + 1) & mask) {
        u64 v = tab[i];
        if (v == h) return false;
        if (!v) { v = atomicCAS((unsigned long long*)&tab[i], 0ull, (unsigned long long)h); if (!v) return true; if (v == h) return false; }
    }
    atomicAdd(crowded, 1u);
    return true;  // table crowded: allow a possible duplicate rather than lose the state
}
__device__ inline bool fullRun(const u8* c, int n, int hid) {
    if (n - hid < 13) return false;
    for (int i = 1; i < 13; ++i) if (c[n - 1 - i] != c[n - 1] + i) return false;
    return true;
}
// Rebuild the packed state with new column contents: src gives per column (offset, kept length) plus an appended piece.
// False if tableau + stock + 13 * completed runs is not 104 (checked for every state written).
__device__ inline bool rebuild(const State& s, State& o, int f, int d, int n, const u8* row) {
    int off[10], a = 0;
    for (int c = 0; c < 10; ++c) { off[c] = a; a += s.len[c]; }
    const int fo = f >= 0 ? off[f] + s.len[f] - n : 0;
    int w = 0;
    o.dealt = u8(s.dealt + (row != nullptr)); o.done = s.done; o.pad[0] = o.pad[1] = 0;
    for (int c = 0; c < 10; ++c) {
        const int keep = s.len[c] - (c == f ? n : 0), start = w;
        for (int i = 0; i < keep; ++i) o.cards[w++] = s.cards[off[c] + i];
        if (c == d) for (int i = 0; i < n; ++i) o.cards[w++] = s.cards[fo + i];
        if (row) o.cards[w++] = row[c];
        int len = w - start, hid = s.hidden[c];
        if (len && (o.cards[w - 1] & 15) == 1 && fullRun(o.cards + start, len, hid)) { w -= 13; len -= 13; ++o.done; }
        if (len && hid == len) --hid;
        o.len[c] = u8(len); o.hidden[c] = u8(hid);
    }
    const bool conserved = w + 10 * (5 - o.dealt) + 13 * o.done == 104;
    for (; w < 104; ++w) o.cards[w] = 0;
    return conserved;
}

// For every suit: each rank must be missing equally often, and the missing runs add up to s.done. Four bits per rank, one word per suit. --census 0 switches it off.
__device__ inline bool census(const State& s, const u8* stock) {
    u64 n[4] = {}; int cards = 0, gone = 0; for (int c = 0; c < 10; ++c) cards += s.len[c];
    for (int i = 0; i < cards; ++i) n[s.cards[i] >> 4 & 3] += 1ull << (4 * ((s.cards[i] & 15) - 1));
    for (int i = 10 * s.dealt; i < 50; ++i) n[stock[i] >> 4 & 3] += 1ull << (4 * ((stock[i] & 15) - 1));
    for (int u = 0; u < 4; ++u) { const u64 k = n[u] & 15; if (k > 2 || n[u] != k * 0x1111111111111ull) return false; gone += 2 - int(k); }
    return gone == s.done;
}
// MODE 0: the search. For profiling only: 1 = generate, score and hash children without touching any table; 2 = also look them up.
template <int MODE> __global__ void expandK(Dev d, int n) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    const u32 si = d.curSlot[i];
    Slot& S = d.slot[si];
    if (!S.active) return;
    const State s = d.cur[i];
    if (s.dealt != S.stage) return;
    const Tables& t = *d.t;
    View v;
    view(t, s, v);
    u8 top[10], base[10];
    for (int c = 0; c < 10; ++c) { top[c] = v.c[c].top; base[c] = u8(v.c[c].len ? v.c[c].top + v.c[c].run - 1 : 0); }
    u64* tmp = d.tmp + size_t(si) * (size_t(d.tmpMask) + 1);
    const u64* perm = d.perm + size_t(si) * (size_t(d.permMask) + 1);
    Cand buf[8]; int nb = 0; u32 gen = 0; u64 sink = 0;
    auto flush = [&] {
        if (!nb) return;
        const u32 at = atomicAdd(&d.counters[0], u32(nb));
        for (int k = 0; k < nb; ++k) {
            if (at + k >= d.candCap) { atomicAdd(&d.counters[3], 1u); continue; }
            d.cand[at + k] = buf[k];
            atomicAdd(&d.candHist[size_t(si) * BINS + buf[k].bin], 1u);
        }
        nb = 0;
    };
    for (int f = 0; f < 10; ++f) {
        const Col F = v.c[f];
        if (!F.len) continue;
        bool used = false;
        for (int to = 0; to < 10; ++to) {
            if (to == f) continue;
            int lo, hi;
            if (!v.c[to].len) { if (used) continue; used = true; lo = 1; hi = F.run == F.len ? F.run - 1 : F.run; }
            else { lo = hi = (v.c[to].top & 15) - (F.top & 15); if (lo < 1 || lo > F.run) continue; }
            for (int k = lo; k <= hi; ++k) {
                ++gen;
                int sc; u64 h;
                if (v.c[to].len && v.c[to].top == s.cards[F.off + F.len - k] + 1 && v.c[to].run + k == 13) {
                    State o; View q;
                    if (!rebuild(s, o, f, to, k, nullptr)) atomicAdd(&d.counters[8], 1u);
                    view(t, o, q);
                    u8 tp[10], bs[10];
                    for (int c = 0; c < 10; ++c) { tp[c] = q.c[c].top; bs[c] = u8(q.c[c].len ? q.c[c].top + q.c[c].run - 1 : 0); }
                    sc = q.cardSum + t.w[o.dealt].empty[q.empties] + mobility(t.w[o.dealt], tp, bs);
                    h = q.hash;
                    if (!MODE) atomicMax(&S.done, u32(o.done));
                    if (!MODE && o.done == 8) {
                        if (atomicCAS(&S.won, 0u, 1u) == 0) { S.winParent = d.curNode[i]; S.winMove = u32(f << 8 | to << 4 | k); }
                        return;
                    }
                } else { sc = childScore(t, s, v, top, base, f, to, k); h = childHash(t, s, v, f, to, k); }
                h += !h;
                if (MODE == 1) { sink += h + u64(sc); continue; }
                if (MODE == 2) { sink += u64(sc) + contains(perm, d.permMask, h) + 2 * contains(tmp, d.tmpMask, h); continue; }
                if (contains(perm, d.permMask, h) || !insert(tmp, d.tmpMask, h, &d.counters[7])) continue;
                buf[nb++] = {h, binOf(d, sc), u32(i), u32(f << 8 | to << 4 | k), 0};
                if (nb == 8) flush();
            }
        }
    }
    if (MODE) { if (sink == 0x123456789abcdefull) atomicAdd(&d.counters[6], 1u); return; }
    flush();
    atomicAdd(&d.counters[2], gen);
    if (s.dealt < 5 && !v.empties) {
        State o; View q;
        if (!rebuild(s, o, -1, -1, 0, S.stock + 10 * s.dealt)) atomicAdd(&d.counters[8], 1u);
        view(t, o, q);
        u8 tp[10], bs[10];
        for (int c = 0; c < 10; ++c) { tp[c] = q.c[c].top; bs[c] = u8(q.c[c].len ? q.c[c].top + q.c[c].run - 1 : 0); }
        const int b = binOf(d, q.cardSum + t.w[o.dealt].empty[q.empties] + mobility(t.w[o.dealt], tp, bs));
        if (b >= S.poolCut) {
            const u32 at = atomicAdd(&S.poolCount, 1u);
            if (at < d.poolCap) {
                const size_t j = size_t(si) * d.poolCap + at;
                d.pool[S.poolSide][j] = o; d.poolNode[S.poolSide][j] = d.curNode[i]; d.poolBin[S.poolSide][j] = b;
                atomicAdd(&d.poolHist[size_t(si) * BINS + b], 1u);
                atomicMax(&S.poolBest, b);
            } else atomicAdd(&d.counters[5], 1u);
        }
    }
}

// Per slot: turn a histogram into a cutoff bin and the number to accept from that bin.
__device__ inline void cutoff(const u32* hist, int W, int& cut, int& quota, int& best) {
    int sum = 0; cut = 0; quota = 1 << 30; best = -1;
    for (int b = BINS - 1; b >= 0; --b) {
        const int c = int(hist[b]);
        if (c && best < 0) best = b;
        if (sum + c >= W) { cut = b; quota = W - sum; return; }
        sum += c;
    }
}
__global__ void selectK(Dev d, int slots) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= slots || !d.slot[i].active) return;
    Slot& S = d.slot[i];
    int best;
    cutoff(d.candHist + size_t(i) * BINS, d.W, S.candCut, S.candQuota, best);
    S.endBest = best;
    cutoff(d.poolHist + size_t(i) * BINS, d.W, S.poolCut, S.poolQuota, best);
}
__device__ inline bool accept(int bin, int cut, int* quota) { return bin > cut || (bin == cut && atomicSub(quota, 1) > 0); }

__global__ void materializeK(Dev d, int n) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    const Cand c = d.cand[i];
    const u32 si = d.curSlot[c.parent];
    Slot& S = d.slot[si];
    if (!S.active || S.won || !accept(c.bin, S.candCut, &S.candQuota)) return;
    const u32 at = atomicAdd(&d.counters[1], 1u);
    if (at >= d.frontierCap) { atomicAdd(&d.counters[4], 1u); return; }
    insert(d.perm + size_t(si) * (size_t(d.permMask) + 1), d.permMask, c.hash, &d.counters[7]);
    const State s = d.cur[c.parent];
    State o;
    if (!rebuild(s, o, int(c.move >> 8), int(c.move >> 4 & 15), int(c.move & 15), nullptr)) atomicAdd(&d.counters[8], 1u);
    if (d.census && !census(o, S.stock)) atomicAdd(&d.counters[8], 1u);
    d.next[at] = o; d.nextSlot[at] = si; d.nextNode[at] = d.nodeBase + at;
    d.node[d.nodeBase + at] = {d.curNode[c.parent], c.move};
    atomicAdd(&S.frontier, 1u);
}
// mode 0: move a slot's selected pool into the frontier. mode 1: compact it into the other buffer.
__global__ void poolK(Dev d, const u32* list, int n, int mode, const u32* sideFrom) {
    const size_t i = size_t(blockIdx.x) * blockDim.x + threadIdx.x;
    const size_t k = i / d.poolCap; const u32 j = u32(i % d.poolCap);
    if (k >= size_t(n)) return;
    const u32 si = list[k], side = sideFrom[k];
    Slot& S = d.slot[si];
    if (j >= S.winMove) return;  // host stores the old pool size here for the duration of this kernel
    const size_t p = size_t(si) * d.poolCap + j;
    const int b = d.poolBin[side][p];
    if (!accept(b, S.poolCut, &S.poolQuota)) return;
    if (mode) {
        const size_t q = size_t(si) * d.poolCap + atomicAdd(&S.poolCount, 1u);
        d.pool[!side][q] = d.pool[side][p]; d.poolNode[!side][q] = d.poolNode[side][p]; d.poolBin[!side][q] = b;
        atomicAdd(&d.poolHist[size_t(si) * BINS + b], 1u);
        return;
    }
    const u32 at = atomicAdd(&d.counters[1], 1u);
    if (at >= d.frontierCap) { atomicAdd(&d.counters[4], 1u); return; }
    const State o = d.pool[side][p]; if (d.census && !census(o, S.stock)) atomicAdd(&d.counters[8], 1u);
    d.next[at] = o; d.nextSlot[at] = si; d.nextNode[at] = d.nodeBase + at;
    d.node[d.nodeBase + at] = {d.poolNode[side][p], 0xf00u};
    View v;
    view(*d.t, o, v);
    insert(d.perm + size_t(si) * (size_t(d.permMask) + 1), d.permMask, v.hash + !v.hash, &d.counters[7]);
    atomicAdd(&S.frontier, 1u);
}
// Clear the candidate histogram and the level hash table of the listed slots, 8 bytes per thread.
__global__ void clearK(Dev d, const u32* list, size_t n, size_t words) {
    const size_t i = size_t(blockIdx.x) * blockDim.x + threadIdx.x;
    if (i >= n) return;
    const size_t si = list[i / words], w = i % words;
    if (w < BINS / 2) reinterpret_cast<u64*>(d.candHist + si * BINS)[w] = 0; else d.tmp[si * (size_t(d.tmpMask) + 1) + w - BINS / 2] = 0;
}
// Clear `words` 8-byte words of the listed slots in a table with that many words per slot.
__global__ void wipeK(u64* table, const u32* list, size_t n, size_t words) {
    const size_t i = size_t(blockIdx.x) * blockDim.x + threadIdx.x;
    if (i < n) table[list[i / words] * words + i % words] = 0;
}
__global__ void traceK(const Node* node, const u32* starts, int n, u32* out) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    u32 x = starts[i]; int k = 0;
    for (; x != NONE && k < MAXPATH - 1; x = node[x].parent) out[size_t(i) * MAXPATH + k++] = node[x].move;
    out[size_t(i) * MAXPATH + k] = NONE;
}

template <class T> static T* dalloc(size_t n, size_t& total) { T* p; CHECK(hipMalloc((void**)&p, n * sizeof(T))); total += n * sizeof(T); return p; }
template <class T> static void up(T* d, const T* h, size_t n) { CHECK(hipMemcpy(d, h, n * sizeof(T), hipMemcpyHostToDevice)); }
template <class T> static void down(T* h, const T* d, size_t n) { CHECK(hipMemcpy(h, d, n * sizeof(T), hipMemcpyDeviceToHost)); }
#define GRID(n) dim3(u32((size_t(n) + 255) / 256)), dim3(256)

int main(int argc, char** argv) {
    std::map<std::string, std::string> opt;
    for (int i = 1; i + 1 < argc; i += 2) opt[std::string(argv[i]).substr(2)] = argv[i + 1];
    auto geti = [&](const char* k, long d) { return opt.contains(k) ? std::stol(opt[k]) : d; };
    const int W = int(geti("width", 4096)), slots = int(geti("slots", std::max(1L, (1L << 20) / W)));
    const int maxDepth = int(geti("depth", 90)), patience = int(geti("patience", 8)), endDepth = int(geti("end-depth", 260)), endPatience = int(geti("end-patience", 45));
    const double memLimit = 13.0 * (1ull << 30);
    auto weights = opt.contains("weights") ? spider::loadWeights(opt["weights"]) : spider::defaultWeights();
    auto tables = spider::expandWeights(weights);
    auto T = std::make_unique<Tables>();
    std::memcpy(T->w, tables.data(), sizeof T->w); std::memcpy(T->card, spider::kZobrist.card, sizeof T->card);
    std::memcpy(T->hidden, spider::kZobrist.hidden, sizeof T->hidden); std::memcpy(T->column, spider::kZobrist.column, sizeof T->column);

    size_t mem = 0;
    Dev d{};
    d.W = W; d.census = int(geti("census", 1)); d.binLo = int(geti("bin-lo", -14000)); d.binShift = int(geti("bin-shift", 3));
    d.frontierCap = u32(std::min<size_t>(size_t(slots) * W * 2, 1u << 30));
    d.candCap = u32(std::min<size_t>(size_t(slots) * W * size_t(geti("fanout", 24)), 1u << 31));
    d.tmpMask = std::bit_ceil(u32(W) * u32(geti("tmp", 24))) - 1; d.permMask = std::bit_ceil(u32(W) * u32(geti("perm", 100))) - 1;
    d.poolCap = u32(W) * 4;
    const size_t F = d.frontierCap, S = size_t(slots);
    auto dt = dalloc<Tables>(1, mem); up(dt, T.get(), 1); d.t = dt;
    d.slot = dalloc<Slot>(S, mem);
    d.cur = dalloc<State>(F, mem); d.next = dalloc<State>(F, mem);
    d.curNode = dalloc<u32>(F, mem); d.nextNode = dalloc<u32>(F, mem); d.curSlot = dalloc<u32>(F, mem); d.nextSlot = dalloc<u32>(F, mem);
    d.cand = dalloc<Cand>(d.candCap, mem); d.counters = dalloc<u32>(NC_, mem);
    d.candHist = dalloc<u32>(S * BINS, mem); d.poolHist = dalloc<u32>(S * BINS, mem);
    d.tmp = dalloc<u64>(S * (size_t(d.tmpMask) + 1), mem); d.perm = dalloc<u64>(S * (size_t(d.permMask) + 1), mem);
    for (int k = 0; k < 2; ++k) { d.pool[k] = dalloc<State>(S * d.poolCap, mem); d.poolNode[k] = dalloc<u32>(S * d.poolCap, mem); d.poolBin[k] = dalloc<int>(S * d.poolCap, mem); }
    u32* list = dalloc<u32>(S, mem); u32* sides = dalloc<u32>(S, mem); u32* traces = dalloc<u32>(S * MAXPATH, mem);
    // The log is only reset when every slot is empty, so work proceeds in batches of `slots` deals.
    const size_t nodeCap = std::min<size_t>(size_t((memLimit - double(mem)) / sizeof(Node)), size_t(S) * W * 700);
    if (double(mem) > memLimit || nodeCap < S * W * 100) { std::fprintf(stderr, "needs too much VRAM (%.1f GiB): reduce --slots or --width\n", double(mem) / (1 << 30)); return 2; }
    d.node = dalloc<Node>(nodeCap, mem);
    std::fprintf(stderr, "slots=%d width=%d vram=%.2f GiB\n", slots, W, double(mem) / (1 << 30));

    std::vector<Slot> sl(S);
    std::vector<std::string> ids(S), decks(S);
    std::vector<int> stage(S), depth(S), stale(S), best(S); std::vector<std::vector<spider::Move>> before(S);
    std::vector<double> took(S);
    double totalSec = 0, children = 0; long solved = 0, deals = 0, dropped = 0, levels = 0;
    // --profile 1: synchronise after every phase and add up the time spent in it. --clear-all 1: the frozen study's clearing of every slot.
    const bool profile = geti("profile", 0), clearAll = geti("clear-all", 0), oneByOne = geti("wipe-each", 0), split = geti("profile", 0) == 2;
    enum { LOAD, UPLOAD, CLEAR, EXPAND, SELECT, MATERIALIZE, READBACK, HOST, POOL, TRACE, OUTPUT, XGEN, XLOOK, PHASES };
    const char* phaseName[PHASES] = {"load", "upload", "clear", "expand", "select", "materialize", "readback", "host", "pool", "trace", "output", "[generate]", "[+lookup]"};
    double phase[PHASES] = {}; double slotLevels = 0, aliveLevels = 0, frontierSum = 0; long lowLevels = 0; double lowTime = 0;
    auto lapAt = std::chrono::steady_clock::now();
    const auto lap = [&](int k) { if (!profile) return; CHECK(hipDeviceSynchronize()); const auto t = std::chrono::steady_clock::now(); phase[k] += std::chrono::duration<double>(t - lapAt).count(); lapAt = t; };
    bool more = true;
    while (more) {
        std::vector<State> init; std::vector<u32> initSlot, minus;
        int n = 0;
        for (std::string line; n < slots && (more = bool(std::getline(std::cin, line)));) {
            std::istringstream in(line);
            if (!(in >> ids[n] >> decks[n])) continue;
            const auto deck = spider::parseDeck(decks[n]);
            const auto pos = spider::initialPosition(deck);
            // Optional: moves already played, separated by commas; the beam starts from there.
            std::string played; in >> played; std::replace(played.begin(), played.end(), ',', ' ');
            State s{}; const auto prefix = spider::parseMoves(played);
            { static const auto none = spider::expandWeights(spider::Weights{}); auto bd = std::make_unique<spider::Board<>>(); spider::Undo undo; bd->init(pos.stock, none); bd->load(pos); for (auto m : prefix) bd->make(m, undo); spider::Packed q; bd->save(q); static_assert(sizeof(State) == sizeof q); std::memcpy(&s, &q, sizeof q); bd->census("upload"); }
            { int cards = 10 * (5 - s.dealt) + 13 * s.done; for (int c = 0; c < 10; ++c) cards += s.len[c]; if (cards != 104) { std::fprintf(stderr, "%s: cards not conserved at upload\n", ids[n].c_str()); return 4; } }
            before[n] = prefix;
            Slot x{}; std::copy(pos.stock.begin(), pos.stock.end(), x.stock);
            x.active = 1; x.poolBest = -1; sl[n] = x;
            depth[n] = stale[n] = 0; stage[n] = s.dealt; sl[n].stage = s.dealt; best[n] = -1;
            init.push_back(s); initSlot.push_back(u32(n)); minus.push_back(NONE);
            ++n;
        }
        if (!n) break;
        long lost[5] = {}; bool logFull = false;
        const auto t0 = std::chrono::steady_clock::now();
        auto since = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
        up(d.cur, init.data(), init.size()); up(d.curSlot, initSlot.data(), init.size()); up(d.curNode, minus.data(), init.size());
        CHECK(hipMemset(d.perm, 0, S * (size_t(d.permMask) + 1) * 8)); CHECK(hipMemset(d.poolHist, 0, S * BINS * 4));
        u32 frontier = u32(n); d.nodeBase = 0; int alive = n;
        lap(LOAD);
        while (alive && frontier) {
            ++levels; slotLevels += n; aliveLevels += alive; frontierSum += frontier;
            const auto levelStart = since(); const bool low = alive * 10 < n;
            up(d.slot, sl.data(), size_t(n));
            CHECK(hipMemset(d.counters, 0, NC_ * 4));
            lap(UPLOAD);
            if (clearAll || alive * 2 > n || n < 8) {
                CHECK(hipMemset(d.candHist, 0, size_t(n) * BINS * 4)); CHECK(hipMemset(d.tmp, 0, size_t(n) * (size_t(d.tmpMask) + 1) * 8));
            } else {  // finished deals need no clearing
                std::vector<u32> on;
                for (int i = 0; i < n; ++i) if (sl[i].active) on.push_back(u32(i));
                up(list, on.data(), on.size());
                const size_t words = BINS / 2 + size_t(d.tmpMask) + 1;
                clearK<<<GRID(on.size() * words)>>>(d, list, on.size() * words, words);
            }
            lap(CLEAR);
            if (split) { expandK<1><<<GRID(frontier)>>>(d, int(frontier)); lap(XGEN); }
            expandK<0><<<GRID(frontier)>>>(d, int(frontier));
            lap(EXPAND);
            if (split) { expandK<2><<<GRID(frontier)>>>(d, int(frontier)); lap(XLOOK); }
            selectK<<<GRID(n)>>>(d, n);
            lap(SELECT);
            u32 cnt[NC_];
            down(cnt, d.counters, NC_);
            if (cnt[8]) { std::fprintf(stderr, "cards not conserved in %u states: stopping\n", cnt[8]); return 4; }
            lap(READBACK);
            children += cnt[2];
            const u32 nc = std::min(cnt[0], d.candCap);
            if (size_t(d.nodeBase) + d.frontierCap > nodeCap) { std::fprintf(stderr, "node log full, abandoning %d deals\n", alive); logFull = true; break; }
            if (nc) materializeK<<<GRID(nc)>>>(d, int(nc));
            lap(MATERIALIZE);
            down(sl.data(), d.slot, size_t(n));
            lap(READBACK);
            // Stage control on the host.
            std::vector<u32> go, goSide, comp, compSide;
            for (int i = 0; i < n; ++i) if (sl[i].active) {
                Slot& s = sl[i];
                s.poolCount = std::min(s.poolCount, d.poolCap);
                const int now = stage[i] < 5 ? s.poolBest : s.endBest;
                if (now > best[i]) { best[i] = now; stale[i] = 0; } else ++stale[i];
                ++depth[i];
                if (s.won) { s.active = 0; took[i] = since(); --alive; continue; }
                const bool end = !s.frontier || depth[i] >= (stage[i] < 5 ? maxDepth : endDepth) || stale[i] >= (stage[i] < 5 ? patience : endPatience);
                if (end && (stage[i] == 5 || !s.poolCount)) { s.active = 0; took[i] = since(); --alive; continue; }
                if (end) { go.push_back(u32(i)); goSide.push_back(s.poolSide); s.winMove = s.poolCount; s.poolCount = 0; s.stage = u8(++stage[i]); depth[i] = stale[i] = 0; best[i] = -1; s.poolBest = -1; }
                else if (s.poolCount > d.poolCap / 2) { comp.push_back(u32(i)); compSide.push_back(s.poolSide); s.winMove = s.poolCount; s.poolCount = 0; s.poolSide ^= 1; }
                s.frontier = 0;
            }
            lap(HOST);
            if (!comp.empty() || !go.empty()) {
                up(d.slot, sl.data(), size_t(n));
                const auto wipe = [&](void* table, const std::vector<u32>& who, size_t words) {  // `list` already holds `who`
                    if (oneByOne) for (u32 i : who) CHECK(hipMemset((u64*)table + size_t(i) * words, 0, words * 8));
                    else wipeK<<<GRID(who.size() * words)>>>((u64*)table, list, who.size() * words, words);
                };
                if (!comp.empty()) {
                    up(list, comp.data(), comp.size()); up(sides, compSide.data(), comp.size());
                    wipe(d.poolHist, comp, BINS / 2);
                    poolK<<<GRID(comp.size() * d.poolCap)>>>(d, list, int(comp.size()), 1, sides);
                    CHECK(hipDeviceSynchronize());
                }
                if (!go.empty()) {
                    up(list, go.data(), go.size()); up(sides, goSide.data(), go.size());
                    wipe(d.perm, go, size_t(d.permMask) + 1);
                    poolK<<<GRID(go.size() * d.poolCap)>>>(d, list, int(go.size()), 0, sides);
                    CHECK(hipDeviceSynchronize());
                    wipe(d.poolHist, go, BINS / 2);
                }
                down(sl.data(), d.slot, size_t(n));
                for (u32 i : go) { sl[i].poolCut = 0; sl[i].poolCount = 0; }
            }
            lap(POOL);
            down(cnt, d.counters, NC_);
            if (cnt[8]) { std::fprintf(stderr, "cards not conserved in %u states: stopping\n", cnt[8]); return 4; }
            for (int k = 0; k < 5; ++k) lost[k] += cnt[3 + k];
            frontier = std::min(cnt[1], d.frontierCap);
            d.nodeBase += frontier;
            std::swap(d.cur, d.next); std::swap(d.curNode, d.nextNode); std::swap(d.curSlot, d.nextSlot);
            lap(READBACK);
            if (low) { ++lowLevels; lowTime += since() - levelStart; }
        }
        std::vector<u32> starts(static_cast<size_t>(n), NONE);
        for (int i = 0; i < n; ++i) if (sl[i].won) starts[i] = sl[i].winParent;
        up(list, starts.data(), size_t(n));
        traceK<<<GRID(n)>>>(d.node, list, n, traces);
        std::vector<u32> tr(size_t(n) * MAXPATH);
        down(tr.data(), traces, tr.size());
        lap(TRACE);
        const double sec = since();
        totalSec += sec;
        // Anything that made this batch less than a faithful beam search is recorded with every deal in it.
        std::string batchNote;
        const char* what[5] = {"cand_overflow", "frontier_overflow", "pool_overflow", "clamped_high", "crowded_table"};
        for (int k = 0; k < 5; ++k) if (lost[k]) { batchNote += (batchNote.empty() ? "" : " ") + std::string(what[k]) + "=" + std::to_string(lost[k]); dropped += lost[k]; }
        for (int i = 0; i < n; ++i) {
            std::vector<spider::Move> mv;
            bool ok = false;
            if (sl[i].won) {
                for (u32* p = &tr[size_t(i) * MAXPATH]; *p != NONE; ++p) mv.push_back(spider::Move::unpack(std::uint16_t(*p)));
                std::reverse(mv.begin(), mv.end());
                mv.push_back(spider::Move::unpack(std::uint16_t(sl[i].winMove)));
                mv.insert(mv.begin(), before[i].begin(), before[i].end());
                ok = spider::verifySolution(decks[i], spider::movesText(mv)).ok;
            }
            std::string note = batchNote;
            if (logFull && sl[i].active) note += (note.empty() ? "" : " ") + std::string("node_log_full");
            ++deals; solved += ok;
            std::printf("{\"id\":\"%s\",\"status\":\"%s\",\"verified\":%s,\"method\":\"gpubeam\",\"moves\":%zu,\"width\":%d,\"best_done\":%u,\"stage\":%d,\"wall\":%.4f,\"gpu\":%.5f,\"note\":\"%s\",\"solution\":\"%s\"}\n",
                        ids[i].c_str(), ok ? "SOLVED" : sl[i].won ? "ERROR" : "UNKNOWN", ok ? "true" : "false", mv.size(), W, sl[i].done, stage[i], took[i], sec / n, note.c_str(), spider::movesText(mv).c_str());
        }
        std::fflush(stdout);
        lap(OUTPUT);
    }
    if (profile) {
        double all = 0; for (double x : phase) all += x;
        for (int k = 0; k < PHASES; ++k) std::fprintf(stderr, "  %-12s %7.3f s %5.1f%%\n", phaseName[k], phase[k], 100 * phase[k] / all);
        std::fprintf(stderr, "  slots alive on average %.1f%%, frontier fill %.1f%%, levels with under 10%% alive %ld (%.1f%% of time)\n", 100 * aliveLevels / slotLevels, 100 * frontierSum / (slotLevels * W), lowLevels, 100 * lowTime / all);
    }
    std::fprintf(stderr, "deals=%ld solved=%ld rate=%.4f gpu_wall=%.2fs children=%.3g children/s=%.3g levels=%ld dropped=%ld deals/s=%.2f\n", deals, solved, double(solved) / double(std::max(1L, deals)),
                 totalSec, children, children / totalSec, levels, dropped, double(deals) / totalSec);
    return 0;
}
