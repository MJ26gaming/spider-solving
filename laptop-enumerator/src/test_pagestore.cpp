// Randomised test of pagestore.h against a plain reference, with tiny cache budgets so pages are packed and unpacked constantly.
#include "pagestore.h"
#include <cassert>
#include <mutex>
#include <random>
#include <vector>
#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main() {
    using ps::u64;
    for (int round = 0; round < 6; round++) {
        std::mt19937_64 rng(round + 1);
        ps::Pool pool; pool.budget = (round % 3) * 3 * ps::BYTES;   // 0, 3 or 6 dense pages
        const u64 space = 23 * ps::BITS + 77;
        ps::Set s; s.init(space, &pool); std::vector<bool> ref(space);
        std::vector<u64> w(ps::WORDS);
        for (int op = 0; op < 400000; op++) {
            const u64 kind = rng() % 1000, pg = rng() % s.pages;
            // different pages get different densities, so every state occurs, including full
            u64 i = pg * ps::BITS + (pg % 4 == 0 ? rng() % 500 : pg % 4 == 1 ? (op % ps::BITS) : rng() % ps::BITS);
            if (i >= space) i = space - 1;
            if (kind < 990) { const bool fresh = s.set(i); CHECK(fresh == !ref[i]); ref[i] = true; }
            else if (kind < 993) {   // take and clear
                const bool any = s.take(pg, w.data());
                bool want = false;
                for (u64 k = 0; k < ps::BITS && pg * ps::BITS + k < space; k++) { const bool r = ref[pg * ps::BITS + k]; want |= r; CHECK(r == (any && (w[k / 64] >> (k % 64) & 1))); ref[pg * ps::BITS + k] = false; }
                CHECK(any == want);
            } else if (kind < 996) {   // OR a random page image
                const int sparse = rng() % 3; uint32_t added = 0;
                for (int k = 0; k < ps::WORDS; k++) { w[k] = sparse == 0 ? 0 : sparse == 1 ? rng() & rng() : ~0ULL; }
                if (!sparse) for (int k = 0; k < 40; k++) { const u64 b = rng() % ps::BITS; w[b / 64] |= 1ULL << (b % 64); }
                if (pg + 1 == s.pages) continue;
                for (u64 k = 0; k < ps::BITS; k++) if (w[k / 64] >> (k % 64) & 1) { if (!ref[pg * ps::BITS + k]) added++; ref[pg * ps::BITS + k] = true; }
                CHECK(s.orPage(pg, w.data()) == added);
            } else {
                const bool any = s.read(pg, w.data());
                for (u64 k = 0; k < ps::BITS && pg * ps::BITS + k < space; k += 1 + rng() % 7) CHECK(ref[pg * ps::BITS + k] == (any && (w[k / 64] >> (k % 64) & 1)));
            }
        }
        u64 n = 0; for (bool b : ref) n += b;
        CHECK(s.count() == n);
        printf("round %d: budget %lld, %llu bits set, packs %llu, unpacks %llu: ok\n", round, (long long)pool.budget, (unsigned long long)n, (unsigned long long)pool.packs.load(), (unsigned long long)pool.unpacks.load());
        s.drop(); CHECK(pool.held() == 0);
    }
    {   // threads: each index must be reported new exactly once
        ps::Pool pool; pool.budget = 4 * ps::BYTES; const u64 space = 8 * ps::BITS; ps::Set s; s.init(space, &pool);
        std::vector<std::atomic<int>> won(space);
        std::vector<std::thread> th;
        for (int t = 0; t < 4; t++) th.emplace_back([&, t] { std::mt19937_64 r(t); for (int k = 0; k < 300000; k++) { const u64 i = r() % space; if (s.set(i)) won[i]++; } });
        for (auto &x : th) x.join();
        u64 n = 0; for (auto &x : won) { CHECK(x <= 1); n += x; }
        CHECK(s.count() == n);
        s.drop(); CHECK(pool.held() == 0);
        printf("4 threads: %llu new indices, each reported once: ok\n", (unsigned long long)n);
    }
    printf("PAGESTORE TEST PASSED\n");
}
