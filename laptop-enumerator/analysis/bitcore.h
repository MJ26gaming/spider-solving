// bitenum DECK THREADS STOP_LAYER_RANK [verify]        in-memory prototype: one bit per configuration of each class
// bitenum DECK THREADS class FILE                      closure of the single class held in one pending file (nothing written)
// Exploration stops before layer rank STOP_LAYER_RANK (200*stage + turned + runs). TEST build: env SAMPLE5 as in the enumerator.
#include "../src/codec.h"

static const int PAGEBITS = 15;   // 4 KiB pages, allocated on first use
struct Bits {
    u64 pages = 0; std::unique_ptr<std::atomic<std::atomic<u64> *>[]> page; std::atomic<u64> used{0};
    void init(u64 n) { pages = (n + (1u << PAGEBITS) - 1) >> PAGEBITS; page.reset(new std::atomic<std::atomic<u64> *>[pages]()); }
    static std::atomic<u64> live, peak;
    std::atomic<u64> *get(u64 p) {
        std::atomic<u64> *x = page[p].load();
        if (x) return x;
        std::atomic<u64> *fresh = new std::atomic<u64>[1 << (PAGEBITS - 6)]();
        if (page[p].compare_exchange_strong(x, fresh)) { used++; u64 now = (live += 4096); for (u64 o = peak; now > o && !peak.compare_exchange_weak(o, now);) {} return fresh; }
        delete[] fresh; return x;
    }
    bool set(u64 i) { std::atomic<u64> *p = get(i >> PAGEBITS); const u64 b = 1ULL << (i & 63); return !(p[(i >> 6) & ((1 << (PAGEBITS - 6)) - 1)].fetch_or(b) & b); }
    void drop() { for (u64 p = 0; p < pages; p++) if (auto *x = page[p].load()) { delete[] x; page[p] = nullptr; live -= 4096; } used = 0; }
    ~Bits() { if (page) drop(); }
};
std::atomic<u64> Bits::live{0}, Bits::peak{0};

struct Class {
    std::unique_ptr<Codec> codec; u8 down[10], removed[4]; u64 key; int nbreaks, stage;
    Bits seen, todo; std::atomic<u64> pending{0}; std::once_flag once;
};
struct Totals { std::atomic<u64> states{0}, moves{0}, deals{0}, empty{0}, wins{0}, perStage[6]{}; } T;

static std::mutex mapLock;
static std::map<int, std::unordered_map<std::string, std::unique_ptr<Class>>> waiting;   // rank -> classes
static bool verifyMode = false;

static Class *classOf(const State &q, int rank, int nb) {
    std::string k = classKey(q);
    Class *c;
    { std::lock_guard<std::mutex> g(mapLock); auto &p = waiting[rank][k]; if (!p) p.reset(new Class); c = p.get(); }
    std::call_once(c->once, [&] {
        c->codec.reset(new Codec(q)); memcpy(c->down, q.down, 10); memcpy(c->removed, q.removed, 4); c->key = keyOf(q); c->nbreaks = nb; c->stage = q.stage;
        c->seen.init(c->codec->space); c->todo.init(c->codec->space);
    });
    return c;
}
static void arrive(Class &c, const State &q) {
    const u64 i = c.codec->rank(q);
    if (verifyMode) {   // the index must be in range and reproduce exactly this position
        if (i >= c.codec->space) FATAL(12, "INTERNAL: index out of range");
        State back; c.codec->unrank(i, q.down, q.removed, back);
        u8 a[MAXREC + 8], b[MAXREC + 8]; const int la = pack(q, a), lb = pack(back, b);
        if (la != lb || memcmp(a, b, la)) FATAL(12, "INTERNAL: index does not reproduce the position");
    }
    if (c.seen.set(i)) { c.todo.set(i); c.pending++; }
}

static int stopRank = 0;
static bool closureOnly = false;
static void expand(Class &c, const State &p, u64 &moves, u64 &deals) {
    uint16_t pbr[128]; const int pnb = breaks(p, pbr);
    const int rank = rankNumber(p, pnb);
    bool empty = false; for (int i = 0; i < 10; i++) if (!p.n[i]) empty = true;
    T.states++; T.perStage[p.stage]++; if (empty) T.empty++;
    if (p.removed[0] + p.removed[1] + p.removed[2] + p.removed[3] == 8) T.wins++;
    State q;
    auto copy = [&]() {
        q.stage = p.stage; memcpy(q.removed, p.removed, 4); memcpy(q.n, p.n, 10); memcpy(q.down, p.down, 10);
        for (int i = 0; i < 10; i++) memcpy(q.c[i], p.c[i], p.n[i]);
    };
    auto emit = [&]() {
        uint16_t br[128]; const int nb = breaks(q, br);
        if (keyOf(q) == c.key && nb == pnb) { arrive(c, q); return; }
        const int r = rankNumber(q, nb);
        if (r <= rank) FATAL(8, "INTERNAL: successor not after parent");
        if (closureOnly || r / 128 >= stopRank) return;
        arrive(*classOf(q, r, nb), q);
    };
    if (p.stage < 5 && !empty) {
        copy(); q.stage++;
        for (int i = 0; i < 10; i++) q.c[i][q.n[i]++] = stockRow[p.stage][i];
        for (int i = 0; i < 10; i++) settle(q, i);
        deals++;
#ifdef TEST
        static const u64 mod = strtoull(getenv("SAMPLE5"), 0, 10); u8 t[MAXREC + 8]; const int tl = pack(q, t);
        if (q.stage < 5 || hashRec(t, tl) % mod == 0)
#endif
        emit();
    }
    for (int f = 0; f < 10; f++)
        for (int len = 1; len <= p.n[f] - p.down[f]; len++) {
            const int head = p.c[f][p.n[f] - len];
            if (len > 1 && (rankOf(head) == 0 || p.c[f][p.n[f] - len + 1] != head - 1)) break;
            for (int t = 0; t < 10; t++) {
                if (t == f || (p.n[t] && rankOf(p.c[t][p.n[t] - 1]) != rankOf(head) + 1)) continue;
                copy();
                memcpy(q.c[t] + q.n[t], q.c[f] + q.n[f] - len, len); q.n[t] += len; q.n[f] -= len;
                settle(q, f); settle(q, t);
                moves++; emit();
            }
        }
}
static void close(Class &c, int threads, bool progress) {
    auto t0 = std::chrono::steady_clock::now(), last = t0;
    for (int sweep = 0; c.pending.load(); sweep++) {
        std::atomic<u64> next{0};
        auto run = [&](int me) {
            u64 moves = 0, deals = 0; State p;
            for (u64 pg; (pg = next++) < c.todo.pages;) {
                std::atomic<u64> *w = c.todo.page[pg].load();
                if (!w) continue;
                for (int i = 0; i < 1 << (PAGEBITS - 6); i++)
                    for (u64 bits; (bits = w[i].exchange(0));)
                        while (bits) {
                            const int b = __builtin_ctzll(bits); bits &= bits - 1;
                            c.codec->unrank((pg << PAGEBITS) + i * 64 + b, c.down, c.removed, p);
                            expand(c, p, moves, deals);
                            c.pending--;
                        }
                if (progress && me == 0 && std::chrono::steady_clock::now() - last > std::chrono::seconds(20)) {
                    last = std::chrono::steady_clock::now();
                    printf("  t=%.0fs sweep %d: expanded %llu, waiting %llu\n", std::chrono::duration<double>(last - t0).count(), sweep, (unsigned long long)T.states.load(), (unsigned long long)c.pending.load()); fflush(stdout);
                }
            }
            T.moves += moves; T.deals += deals;
        };
        std::vector<std::thread> th; for (int i = 1; i < threads; i++) th.emplace_back(run, i);
        run(0); for (auto &t : th) t.join();
    }
}
