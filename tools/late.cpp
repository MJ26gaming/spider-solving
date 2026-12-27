// late STREAM START COUNT THREADS MINSTAGE: random deals whose first possible event (structural rule) needs at least MINSTAGE stock rows; "id stage deck". Lost deals are printed with stage 9.
#include <atomic>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include "spider/deal.hpp"
#include "spider/stuck.hpp"
using namespace spider;
int main(int, char** a) {
    const std::string stream = a[1]; const long long start = atoll(a[2]), count = atoll(a[3]); const int T = atoi(a[4]), least = atoi(a[5]);
    std::atomic<long long> next{0}; std::mutex mu; std::vector<std::jthread> pool; std::atomic<long long> hist[10] = {};
    for (int k = 0; k < T; ++k) pool.emplace_back([&] {
        for (long long i; (i = next.fetch_add(4096)) < count;) for (long long j = i; j < std::min(count, i + 4096); ++j) {
            const auto id = std::uint64_t(start + j); const Deck d = generateDeck(stream, id);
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
