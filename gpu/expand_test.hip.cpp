// Correctness and throughput of device expansion against the CPU engine.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <vector>
#include "expand.hpp"
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/search.hpp"
using namespace gpu;
#define CHECK(x) do { hipError_t e = (x); if (e != hipSuccess) { std::printf("HIP error %s at %d\n", hipGetErrorString(e), __LINE__); return 1; } } while (0)

// Fold every child's (move, score, hash) into two sums so that a single mismatch is visible per state.
__global__ void expandKernel(const Tables* t, const State* s, int n, u64* digest, u32* count, int reps) {
    const int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    u64 acc = 0; u32 cnt = 0;
    for (int rep = 0; rep < reps; ++rep) {
        const State st = s[(i + rep) % n];
        View v;
        view(*t, st, v);
        u8 top[10], base[10];
        for (int c = 0; c < 10; ++c) { top[c] = v.c[c].top; base[c] = u8(v.c[c].len ? v.c[c].top + v.c[c].run - 1 : 0); }
        for (int f = 0; f < 10; ++f) {
            const Col& F = v.c[f];
            if (!F.len) continue;
            bool used = false;
            for (int d = 0; d < 10; ++d) {
                if (d == f) continue;
                int lo, hi;
                if (!v.c[d].len) { if (used) continue; used = true; lo = 1; hi = F.run == F.len ? F.run - 1 : F.run; }
                else { lo = hi = (v.c[d].top & 15) - (F.top & 15); if (lo < 1 || lo > F.run) continue; }
                for (int k = lo; k <= hi; ++k) {
                    ++cnt;
                    if (v.c[d].len && v.c[d].top == s[(i + rep) % n].cards[F.off + F.len - k] + 1 && v.c[d].run + k == 13) continue;
                    const u64 h = childHash(*t, st, v, f, d, k);
                    const int sc = childScore(*t, st, v, top, base, f, d, k);
                    acc += mix64(h ^ u64(u32(sc)) << 16 ^ u64(f << 8 | d << 4 | k));
                }
            }
        }
    }
    digest[i] = acc; count[i] = cnt;
}

int main() {
    auto tables = spider::expandWeights(spider::defaultWeights());
    auto T = std::make_unique<Tables>();
    std::memcpy(T->w, tables.data(), sizeof T->w);
    std::memcpy(T->card, spider::kZobrist.card, sizeof T->card);
    std::memcpy(T->hidden, spider::kZobrist.hidden, sizeof T->hidden);
    std::memcpy(T->column, spider::kZobrist.column, sizeof T->column);
    // Sample states: greedy-ish random walks, so that runs, empties and removals occur.
    std::vector<State> states;
    std::vector<u64> want;
    auto bp = std::make_unique<spider::Board<>>();
    auto& b = *bp;
    std::mt19937_64 rng(5);
    std::vector<int> perDeal;
    double cpuSec = 0; u64 cpuChildren = 0;
    for (int g = 0; states.size() < 200000; ++g) {
        auto pos = spider::initialPosition(spider::generateDeck("gputest", g));
        b.init(pos.stock, tables);
        b.load(pos);
        for (int ply = 0; ply < 260; ++ply) {
            spider::Packed p; b.save(p);
            State s; std::memcpy(&s, &p, 128); states.push_back(s);
            spider::Move mv[spider::Board<>::kMaxMoves];
            const int n = b.moves(mv, false);
            u64 acc = 0; int best = -1, bs = INT32_MIN;
            auto t0 = std::chrono::steady_clock::now();
            spider::Board<>::Cached k; b.cache(k);
            for (int j = 0; j < n; ++j) if (!b.completes(mv[j])) {
                int sc; std::uint64_t h; b.child(k, mv[j], sc, h);
                acc += mix64(h ^ u64(u32(sc)) << 16 ^ u64(mv[j].pack()));
                sc += int(rng() % 250);
                if (sc > bs) { bs = sc; best = j; }
            } else { best = j; bs = INT32_MAX; }
            cpuSec += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); cpuChildren += u64(n);
            want.push_back(acc);
            spider::Undo u;
            if (b.canDeal() && (best < 0 || rng() % 30 == 0)) b.make(spider::Move::deal(), u);
            else if (best >= 0) b.make(mv[best], u);
            else break;
            if (b.done == 8) break;
        }
    }
    const int n = int(states.size());
    Tables* dt; State* ds; u64* dd; u32* dc;
    CHECK(hipMalloc((void**)&dt, sizeof(Tables))); CHECK(hipMalloc((void**)&ds, size_t(n) * 128));
    CHECK(hipMalloc((void**)&dd, size_t(n) * 8)); CHECK(hipMalloc((void**)&dc, size_t(n) * 4));
    CHECK(hipMemcpy(dt, T.get(), sizeof(Tables), hipMemcpyHostToDevice));
    CHECK(hipMemcpy(ds, states.data(), size_t(n) * 128, hipMemcpyHostToDevice));
    expandKernel<<<(n + 255) / 256, 256>>>(dt, ds, n, dd, dc, 1);
    CHECK(hipDeviceSynchronize());
    std::vector<u64> got(n); std::vector<u32> cnt(n);
    CHECK(hipMemcpy(got.data(), dd, size_t(n) * 8, hipMemcpyDeviceToHost));
    int bad = 0;
    for (int i = 0; i < n; ++i) bad += got[i] != want[i];
    std::printf("states=%d mismatches=%d\n", n, bad);
    const int reps = 200;
    auto t0 = std::chrono::steady_clock::now();
    expandKernel<<<(n + 255) / 256, 256>>>(dt, ds, n, dd, dc, reps);
    CHECK(hipDeviceSynchronize());
    const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK(hipMemcpy(cnt.data(), dc, size_t(n) * 4, hipMemcpyDeviceToHost));
    double total = 0; for (auto c : cnt) total += c;
    std::printf("GPU: %.3g states/s, %.3g children/s (expand+score+hash only, %.2fs)\n", double(n) * reps / sec, total / sec, sec);
    std::printf("CPU, one thread, busy machine: %.3g children/s (same work, board already loaded)\n", double(cpuChildren) / cpuSec);
    return bad != 0;
}
