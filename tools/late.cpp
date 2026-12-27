// STREAM: xo (xoshiro256** Fisher-Yates, as in scan2) or a dataset name of the study's SHA-256 generator.
// late STREAM START COUNT THREADS MINSTAGE: random deals whose first possible event (structural rule) needs at least MINSTAGE stock rows; "id stage deck". Lost deals are printed with stage 9.
#include <atomic>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include "spider/deal.hpp"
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
    const std::string stream = a[1]; const long long start = atoll(a[2]), count = atoll(a[3]); const int T = atoi(a[4]), least = atoi(a[5]);
    std::atomic<long long> next{0}; std::mutex mu; std::vector<std::jthread> pool; std::atomic<long long> hist[10] = {};
    for (int k = 0; k < T; ++k) pool.emplace_back([&] {
        for (long long i; (i = next.fetch_add(4096)) < count;) for (long long j = i; j < std::min(count, i + 4096); ++j) {
            const auto id = std::uint64_t(start + j); const Deck d = stream == "xo" ? xo(id) : generateDeck(stream, id);
            const Card* col[10]; int len[10] = {}; Card buf[10][6];
            for (int n = 0; n < 54; ++n) buf[n % 10][len[n % 10]++] = d[std::size_t(n)];
            for (int c = 0; c < 10; ++c) col[c] = buf[c];
            int st = 0; if (provablyStuck<10, 13>(col, len, d.data() + 54, 5, (bool (*)[112]) nullptr, &st)) st = 9;
            ++hist[st];
            if (st >= least) { std::lock_guard g(mu); std::cout << id << ' ' << st << ' ' << deckText(d) << '\n'; }
        }
    });
    pool.clear();
    std::cerr << stream << ' ' << start << '+' << count << " first possible stage:"; for (int i = 0; i < 6; ++i) std::cerr << ' ' << hist[i]; std::cerr << " lost " << hist[9] << std::endl;
}
