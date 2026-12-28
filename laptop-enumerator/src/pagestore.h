// Exact paged bit set with adaptive page storage. Every page of 32768 bits is in one of five states:
//   EMPTY   nothing stored            SPARSE  sorted 16-bit offsets (up to SPARSE_MAX)
//   DENSE   512 words                 PACKED  zstd of the 512 words (a dense page evicted from the cache)
//   FULL    nothing stored, all ones
// All conversions are lossless. A page is only read or changed while its lock is held, so threads may use one set freely.
// DENSE pages form a bounded cache: when their total exceeds the budget, a clock hand packs pages not used recently.
// The budget and the counters are shared by all sets of one Pool; reached and waiting sets use separate pools.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <zstd.h>

namespace ps {
typedef uint64_t u64;
static const int PAGEBITS = 15, BITS = 1 << PAGEBITS, WORDS = BITS / 64, BYTES = WORDS * 8;
static const int SPARSE_MAX = 1024;   // 2 KiB of offsets; a dense page is 4 KiB

struct Pool {
    std::atomic<long long> denseBytes{0}, sparseBytes{0}, packedBytes{0}, budget{1LL << 30};
    std::atomic<u64> peakBytes{0}, hits{0}, unpacks{0}, packs{0}, packNanos{0}, unpackNanos{0};
    u64 held() const { return (u64)(denseBytes + sparseBytes + packedBytes); }
    void note() { u64 now = held(); for (u64 o = peakBytes; now > o && !peakBytes.compare_exchange_weak(o, now);) {} }
};

[[noreturn]] inline void die(const char *why) { fprintf(stderr, "PAGESTORE: %s\n", why); _Exit(14); }
inline u64 nanos() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u64)t.tv_sec * 1000000000ULL + t.tv_nsec; }

class Set {
    enum Mode : uint8_t { EMPTY, SPARSE, DENSE, PACKED, FULL };
    struct Page {
        std::atomic<uint8_t> lock{0}; uint8_t mode = EMPTY, used = 0; uint8_t pad = 0;
        uint32_t count = 0, size = 0, cap = 0;   // set bits; bytes of data in use; bytes allocated (SPARSE)
        void *data = nullptr;
    };
    std::unique_ptr<Page[]> page;
    std::atomic<u64> hand{0};

    struct Lock {
        Page &p;
        explicit Lock(Page &p) : p(p) { for (int n = 0; p.lock.exchange(1, std::memory_order_acquire); n++) if (n > 64) std::this_thread::yield(); }
        ~Lock() { p.lock.store(0, std::memory_order_release); }
    };
    static void *must(void *x) { if (!x) die("out of memory"); return x; }
    void release(Page &p) {   // back to EMPTY
        if (p.mode == DENSE) pool->denseBytes -= BYTES;
        else if (p.mode == SPARSE) pool->sparseBytes -= p.cap;
        else if (p.mode == PACKED) pool->packedBytes -= p.size;
        free(p.data); p.data = nullptr; p.mode = EMPTY; p.count = p.size = p.cap = 0;
    }
    // the words of a page in any state, without changing it
    static void expand(const Page &p, u64 *w, Pool *pool) {
        if (p.mode == DENSE) { memcpy(w, p.data, BYTES); return; }
        if (p.mode == FULL) { memset(w, 0xff, BYTES); return; }
        if (p.mode == PACKED) {
            const u64 t = nanos();
            if (ZSTD_decompress(w, BYTES, p.data, p.size) != (size_t)BYTES) die("a packed page does not unpack");
            pool->unpacks++; pool->unpackNanos += nanos() - t; return;
        }
        memset(w, 0, BYTES);
        if (p.mode == SPARSE) { const uint16_t *o = (const uint16_t *)p.data; for (uint32_t i = 0; i < p.count; i++) w[o[i] >> 6] |= 1ULL << (o[i] & 63); }
    }
    void makeDense(Page &p) {
        u64 *w = (u64 *)must(malloc(BYTES));
        expand(p, w, pool);
        const uint32_t n = p.count;
        release(p);
        p.data = w; p.mode = DENSE; p.count = n; p.size = BYTES; pool->denseBytes += BYTES;
    }
    void makeFull(Page &p) { release(p); p.mode = FULL; p.count = BITS; }
    // store words into an empty page in the cheapest exact form
    void store(Page &p, const u64 *w, uint32_t n) {
        if (!n) return;
        if (n == BITS) { p.mode = FULL; p.count = BITS; return; }
        if (n <= SPARSE_MAX) {
            uint16_t *o = (uint16_t *)must(malloc(2 * n)); uint32_t k = 0;
            for (int i = 0; i < WORDS; i++) for (u64 v = w[i]; v; v &= v - 1) o[k++] = (uint16_t)(i * 64 + __builtin_ctzll(v));
            p.data = o; p.mode = SPARSE; p.count = n; p.size = p.cap = 2 * n; pool->sparseBytes += p.cap; return;
        }
        p.data = must(malloc(BYTES)); memcpy(p.data, w, BYTES); p.mode = DENSE; p.count = n; p.size = BYTES; pool->denseBytes += BYTES;
    }
    void packPage(Page &p) {
        static thread_local char out[BYTES + 1024];
        const u64 t = nanos();
        const size_t z = ZSTD_compress(out, sizeof out, p.data, BYTES, 1);
        if (ZSTD_isError(z)) die("compression failed");
        pool->packNanos += nanos() - t; pool->packs++;
        if (z >= (size_t)BYTES * 3 / 4) { p.pad = 1; return; }   // not worth it: stays dense until it changes
        void *d = must(malloc(z)); memcpy(d, out, z);
        free(p.data); pool->denseBytes -= BYTES; p.data = d; p.size = (uint32_t)z; p.mode = PACKED; pool->packedBytes += z;
    }
    // pack pages of this set until the cache is within budget, or two turns of the hand found nothing to do
    void trim() {
        for (u64 step = 0; step < std::min<u64>(2 * pages, 256) && pool->denseBytes > pool->budget; step++) {   // the hand persists
            Page &p = page[hand++ % pages];
            if (p.lock.load(std::memory_order_relaxed) || p.lock.exchange(1, std::memory_order_acquire)) continue;   // never wait here
            if (p.mode == DENSE && !p.pad) { if (p.used) p.used = 0; else packPage(p); }
            p.lock.store(0, std::memory_order_release);
        }
    }

public:
    u64 pages = 0;
    Pool *pool = nullptr;
    void init(u64 space, Pool *pl) {
        pool = pl;
        const u64 n = (space + BITS - 1) >> PAGEBITS;
        if (!page) { pages = n; page.reset(new Page[n]()); }
    }
    // insert; true exactly once for each index
    bool set(u64 i) {
        Page &p = page[i >> PAGEBITS]; const uint32_t o = i & (BITS - 1);
        bool fresh = false, grew = false;
        {
            Lock g(p);
            p.used = 1;
            if (p.mode == PACKED) { makeDense(p); grew = true; }
            if (p.mode == DENSE) {
                pool->hits++;
                u64 &w = ((u64 *)p.data)[o >> 6]; const u64 b = 1ULL << (o & 63);
                if (!(w & b)) { w |= b; fresh = true; p.pad = 0; if (++p.count == BITS) makeFull(p); }
            } else if (p.mode != FULL) {
                uint16_t *a = (uint16_t *)p.data;
                uint16_t *at = std::lower_bound(a, a + p.count, (uint16_t)o);
                if (at == a + p.count || *at != o) {
                    fresh = true;
                    if (p.count == SPARSE_MAX) { makeDense(p); ((u64 *)p.data)[o >> 6] |= 1ULL << (o & 63); p.count++; grew = true; }
                    else {
                        const size_t k = at - a;
                        if (2 * (p.count + 1) > p.cap) {
                            const uint32_t nc = std::min<uint32_t>(2 * SPARSE_MAX, p.cap ? 2 * p.cap : 8);
                            a = (uint16_t *)must(realloc(a, nc)); pool->sparseBytes += nc - p.cap; p.cap = nc; p.data = a;
                        }
                        memmove(a + k + 1, a + k, 2 * (p.count - k)); a[k] = (uint16_t)o; p.count++; p.mode = SPARSE; p.size = 2 * p.count;
                    }
                }
            }
        }
        if (grew) { pool->note(); trim(); }
        return fresh;
    }
    bool nonEmpty(u64 i) const { Page &p = page[i]; Lock g(p); return p.mode != EMPTY; }
    // copy of a page's words; false if the page is empty
    bool read(u64 i, u64 *w) const { Page &p = page[i]; Lock g(p); if (p.mode == EMPTY) return false; expand(p, w, pool); return true; }
    // copy and clear (used for the waiting set)
    bool take(u64 i, u64 *w) { Page &p = page[i]; Lock g(p); if (p.mode == EMPTY) return false; expand(p, w, pool); release(p); return true; }
    // OR words into a page; returns the number of newly set bits
    uint32_t orPage(u64 i, const u64 *w) {
        u64 cur[WORDS]; uint32_t before, after = 0;
        {
            Page &p = page[i]; Lock g(p);
            expand(p, cur, pool); before = p.count;
            for (int k = 0; k < WORDS; k++) { cur[k] |= w[k]; after += __builtin_popcountll(cur[k]); }
            if (after == before) return 0;
            release(p); store(p, cur, after); p.used = 1;
        }
        pool->note(); trim();
        return after - before;
    }
    u64 count() const { u64 n = 0; for (u64 i = 0; i < pages; i++) { Lock g(page[i]); n += page[i].count; } return n; }
    void drop() { if (!page) return; for (u64 i = 0; i < pages; i++) release(page[i]); page.reset(); pages = 0; }
    ~Set() { drop(); }
};
}   // namespace ps
