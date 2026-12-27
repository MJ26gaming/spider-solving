// closure MAXSTATES THREADS SUPPORTLIMIT < "id deck": every position reachable by legal play, to the end of the game. Exact: full positions, compared byte for byte.
// Dropped without expansion: positions the structural rule condemns (no event can follow) and, if SUPPORTLIMIT > 0, positions the support rule condemns (no win can follow).
// Only symmetry used: column order once the stock is gone. LOST: closed without a win. WIN: a winning position exists. LIMIT: undecided.
// e<k>: positions met with k empty columns at most; runs: most runs completed on any kept line.
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
#include "spider/support.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
static std::uint64_t hashOf(const Packed& p) { std::uint64_t w[16], h = 0; std::memcpy(w, &p, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e3779b97f4a7c15ull; return h; }
struct Shard {
    static constexpr std::uint32_t CH = 256;
    std::mutex mu; std::vector<std::unique_ptr<Packed[]>> chunk; std::vector<std::uint32_t> table = std::vector<std::uint32_t>(64); std::uint32_t n = 0;
    const Packed& at(std::uint32_t i) const { return chunk[i / CH][i % CH]; }
    Packed get(std::uint32_t i) { std::lock_guard g(mu); return at(i); }
    std::uint32_t size() { std::lock_guard g(mu); return n; }
    bool add(const Packed& p, std::uint64_t h) {
        std::lock_guard g(mu); h >>= 12;
        if (n * 4ull >= table.size() * 3ull) {
            std::vector<std::uint32_t> t(table.size() * 2);
            for (std::uint32_t i = 0; i < n; ++i) { std::size_t j = (hashOf(at(i)) >> 12) & (t.size() - 1); while (t[j]) j = (j + 1) & (t.size() - 1); t[j] = i + 1; }
            table.swap(t);
        }
        std::size_t j = h & (table.size() - 1);
        for (; table[j]; j = (j + 1) & (table.size() - 1)) if (!std::memcmp(&at(table[j] - 1), &p, 128)) return false;
        if (n % CH == 0) chunk.push_back(std::make_unique_for_overwrite<Packed[]>(CH));
        chunk[n / CH][n % CH] = p; table[j] = ++n; return true;
    }
};
int main(int, char** a) {
    const std::size_t limit = std::size_t(atoll(a[1])), support = std::size_t(atoll(a[3])); const int T = atoi(a[2]);
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto p = initialPosition(parseDeck(d));
        Board<> root; root.init(p.stock, kNoWeights); root.load(p);
        constexpr std::uint32_t N = 4096; auto part = std::make_unique<Shard[]>(N); std::atomic<std::size_t> total{0}, stuck{0}, unsupported{0}; std::atomic<bool> win{false}, full{false}; std::atomic<int> empties{0}, runs{0}, least{99}, stage{0};
        const auto up = [](std::atomic<int>& x, int v) { int o = x; while (o < v && !x.compare_exchange_weak(o, v)); };
        const auto visit = [&](Board<>& b) {
            const Card* col[10]; int len[10], e = 0; for (int c = 0; c < 10; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; e += !len[c]; }
            if (b.done == 8) { win = true; return; }
            up(empties, e); up(runs, b.done); up(stage, b.dealt); { int v = b.hiddenTotal(), o = least; while (o > v && !least.compare_exchange_weak(o, v)); }
            const Card* stk = p.stock.data() + b.dealt * 10;
            Packed s; b.saveCanonical(s); const auto h = hashOf(s);
            if (!e && provablyStuck<10, 13>(col, len, stk, b.dealsLeft())) { ++stuck; return; }
            if (!part[h & (N - 1)].add(s, h)) return;
            ++total;
        };
        visit(root);
        std::vector<std::uint32_t> done(N, 0);
        for (bool more = true; more && !win && !full;) {
            std::vector<std::uint32_t> to(N); more = false; for (std::uint32_t k = 0; k < N; ++k) { to[k] = part[k].size(); more |= to[k] > done[k]; }
            std::atomic<std::uint32_t> at{0}; std::vector<std::jthread> pool;
            for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                auto b = std::make_unique<Board<>>(root); Move mv[Board<>::kMaxMoves + 1]; Undo u;
                for (std::uint32_t q; (q = at++) < N && !win && !full;) for (std::uint32_t j = done[q]; j < to[q] && !win && !full; ++j) {
                    b->load(part[q].get(j));
                    if (support) { const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
                        if (supportProof<10, 13>(col, len, p.stock.data() + b->dealt * 10, b->dealsLeft(), support).lost) { ++unsupported; continue; } }
                    int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal();
                    for (int m = 0; m < n; ++m) { b->make(mv[m], u); visit(*b); b->unmake(u); }
                    if (total > limit) full = true;
                }
            });
            pool.clear(); done = to;
        }
        std::cout << id << (win ? " WIN" : full ? " LIMIT" : " LOST") << " states=" << total << " stuck=" << stuck << " unsupported=" << unsupported << " max-empty=" << empties << " max-runs=" << runs << " least-hidden=" << least << " stage=" << stage
                  << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
