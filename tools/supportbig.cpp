// supportbig THREADS MAXMEMORY_GIB < "id deck": the support rule on initial deals without a limit on the number of states.
// The graph has no cycles. States are grouped by (stock row, progress), progress = cards that have left + runs completed, processed in that order and thrown away.
// A state is 88 bits (3 per column for the unmoved tableau cards, 5 for the unmoved stock cards, 2 per suit for runs), kept in full. Duplicates are removed by sorting.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include "spider/deal.hpp"
#include "spider/support.hpp"
using namespace spider;
using Rule = Support<10, 13>; using S = Rule::S; using K = unsigned __int128;
static K pack(const S& s) { K k = 0; for (int c = 0; c < 10; ++c) k = k << 8 | unsigned(s.h[c] | s.m[c] << 3); for (int u = 0; u < 4; ++u) k = k << 2 | s.comp[u]; return k; }
static S unpack(K k, int stage) { S s; s.stage = std::uint8_t(stage); for (int u = 3; u >= 0; --u) { s.comp[u] = std::uint8_t(k & 3); k >>= 2; } for (int c = 9; c >= 0; --c) { s.h[c] = std::uint8_t(k & 7); s.m[c] = std::uint8_t(k >> 3 & 31); k >>= 8; } return s; }
static int progress(const S& s) { int n = 54 + 10 * s.stage; for (int c = 0; c < 10; ++c) n -= s.h[c] + __builtin_popcount(s.m[c]); for (int u = 0; u < 4; ++u) n += s.comp[u]; return n; }
constexpr int NS = 256, NG = 116;
struct Shard { std::mutex mu; std::vector<K> v; std::size_t clean = 0;
    void tidy() { std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end()); clean = v.size(); }
    void put(const K* a, std::size_t n) { std::lock_guard g(mu); v.insert(v.end(), a, a + n); if (v.size() > 2 * clean + 20000) { const auto o = v.capacity(); tidy(); if (o > 4 * v.size()) v.shrink_to_fit(); } } };
int main(int, char** a) {
    const int T = atoi(a[1]); const std::size_t cap = std::size_t(atof(a[2]) * (1u << 30)) / 16;
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto p = initialPosition(parseDeck(d)); const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = p.columns[c].data(); len[c] = int(p.columns[c].size()); }
        auto part = std::make_unique<Shard[]>(6 * NG * NS); const auto at = [&](int st, int g, int h) -> Shard& { return part[std::size_t((st * NG + g) * NS + h)]; };
        std::atomic<bool> open{false}, full{false}; std::atomic<std::size_t> total{0}, held{0}; std::size_t byStage[6] = {};
        const Rule first(col, len, p.stock.data(), 5); { const K k = pack(first.start()); at(0, 0, 0).put(&k, 1); }
        for (int st = 0; st < 6 && !open && !full; ++st) for (int g = 0; g < NG && !open && !full; ++g) {
            std::atomic<int> next{0}; std::vector<std::jthread> pool; std::atomic<std::size_t> now{0};
            for (int t = 0; t < T; ++t) pool.emplace_back([&] {
                Rule rule(col, len, p.stock.data(), 5); std::vector<std::vector<K>> buf(2 * NG * NS);
                const auto flush = [&](std::size_t i) { auto& b = buf[i]; if (b.empty()) return; const int up = int(i / NS); at(st + up / NG, up % NG, int(i % NS)).put(b.data(), b.size()); b.clear(); };
                for (int h; (h = next++) < NS && !open && !full;) {
                    auto& me = at(st, g, h); me.tidy(); now += me.v.size();
                    for (const K k : me.v) {
                        if (rule.expand(unpack(k, st), [&](const S& n) { const K q = pack(n); const auto z = std::uint64_t(q) * 0x9e3779b97f4a7c15ull ^ std::uint64_t(q >> 64) * 0xd6e8feb86659fd93ull; const std::size_t i = std::size_t(((n.stage - st) * NG + progress(n)) * NS) + (z >> 56); buf[i].push_back(q); if (buf[i].size() >= 512) flush(i); })) { open = true; break; }
                        if (open || full) break;
                    }
                    std::vector<K>().swap(me.v);
                }
                for (std::size_t i = 0; i < buf.size(); ++i) flush(i);
            });
            pool.clear(); total += now; byStage[st] += now;
            std::size_t mem = 0; for (int i = 0; i < 6 * NG * NS; ++i) mem += part[std::size_t(i)].v.capacity(); held = std::max(held.load(), mem); if (mem > cap) full = true;
        }
        std::cout << id << (open ? " open" : full ? " limit" : " LOST") << " states=" << total << " by-stage="; for (auto x : byStage) std::cout << x << ','; std::cout << " peak-GiB=" << double(held) * 16 / (1u << 30) << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
