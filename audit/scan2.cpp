// Streaming screen of random deals with every impossibility rule: scan2 MODE START COUNT THREADS CHAINSTATES
// MODE: ds:<dataset> (SHA-256 generator) | lcg (plspider seeds START..) | lcgr (random plspider seeds) | xo (xoshiro256** Fisher-Yates)
#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include "spider/board.hpp"
#include "spider/capacity.hpp"
#include "spider/chain.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
static std::uint64_t rot(std::uint64_t x, int k) { return x << k | x >> (64 - k); }
static Deck xo(std::uint64_t index) {
    std::uint64_t s[4], z = index * 4 + 0x1234567887654321ull;
    for (auto& v : s) { std::uint64_t t = (z += 0x9e3779b97f4a7c15ull); t = (t ^ t >> 30) * 0xbf58476d1ce4e5b9ull; t = (t ^ t >> 27) * 0x94d049bb133111ebull; v = t ^ t >> 31; }
    auto next = [&] { const auto r = rot(s[1] * 5, 7) * 9, t = s[1] << 17; s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t; s[3] = rot(s[3], 45); return r; };
    Deck d; for (int i = 0; i < 104; ++i) d[std::size_t(i)] = makeCard(i / 13 % 4, i % 13 + 1);
    for (int i = 103; i > 0; --i) std::swap(d[std::size_t(i)], d[std::size_t((unsigned __int128)next() * unsigned(i + 1) >> 64)]);
    return d;
}
int main(int, char** a) {
    const std::string mode = a[1]; const long long start = atoll(a[2]), count = atoll(a[3]); const int T = atoi(a[4]); const std::size_t cl = std::size_t(atoll(a[5]));
    if (mode != "xo" && mode != "lcg" && mode != "lcgr" && !mode.starts_with("ds:")) { std::cerr << "unknown mode\n"; return 2; }
    std::atomic<long long> next{0}, st{0}, cp{0}, ch{0}, lim{0}; std::mutex mu; std::vector<std::jthread> pool; const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < T; ++k) pool.emplace_back([&] {
        for (long long i; (i = next.fetch_add(2048)) < count;) for (long long j = i; j < std::min(count, i + 2048); ++j) {
            const auto id = std::uint64_t(start + j);
            const Deck d = mode == "xo" ? xo(id) : mode == "lcg" ? plspiderDeck(std::uint32_t(id)) : mode == "lcgr" ? plspiderDeck(std::uint32_t(mix64(id + 0x5eed) & 0x7fffffff)) : generateDeck(mode.substr(3), id);
            const Card* col[10]; int len[10]; Card buf[10][6]; int n = 0;  // standard layout: 54 cards row by row, then the stock
            for (int c = 0; c < 10; ++c) { col[c] = buf[c]; len[c] = 0; }
            for (; n < 54; ++n) buf[n % 10][len[n % 10]++] = d[std::size_t(n)];
            const Card* stk = d.data() + 54;
            const bool x = provablyStuck<10, 13>(col, len, stk, 5);
            bool y = false, z = false;
            if (!x && cl) { y = capacityProof<10, 13>(col, len, stk, 5, cl).unwinnable; if (!y) { const auto r = chainProof<10, 13>(col, len, stk, 5, cl); z = r.unwinnable; lim += r.limit; } }
            st += x; cp += y; ch += z;
            if (x || y || z) { std::lock_guard g(mu); std::cout << (x ? "structural " : y ? "capacity " : "chain ") << id << ' ' << deckText(d) << '\n'; }
        }
    });
    pool.clear();
    std::cerr << mode << " start=" << start << " n=" << count << " structural=" << st << " capacity=" << cp << " chain=" << ch << " chain-limit=" << lim << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
}
