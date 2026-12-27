// adversary SECONDS THREADS SEED LIMIT GOAL < "id deck" of lost deals: swap cards while the deal stays lost by complete listing, climbing towards milestones.
// GOAL: empties | runs | exposed. Prints every improvement: "goal value empties runs hidden stage states deck". The results are constructed deals, not samples.
#include <chrono>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
#include "spider/closure.hpp"
#include "spider/deal.hpp"
using namespace spider;
int main(int, char** a) {
    const double secs = atof(a[1]); const int T = atoi(a[2]); const std::uint64_t seed = std::uint64_t(atoll(a[3])); const std::size_t limit = std::size_t(atoll(a[4])); const std::string goal = a[5];
    std::vector<Deck> base; for (std::string id, d; std::cin >> id >> d;) base.push_back(parseDeck(d));
    std::mutex mu; double top = -1; std::vector<std::jthread> pool; const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < T; ++k) pool.emplace_back([&, k] {
        std::mt19937_64 rng(seed * 100 + std::uint64_t(k));
        const auto left = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < secs; };
        const auto value = [&](const Closure& r) {
            const double open = 44 - r.hidden + 0.0; // face-down cards turned up on the best line
            return goal == "runs" ? 1000.0 * r.runs + 40 * r.empties + open : goal == "exposed" ? 100.0 * open + 5 * r.empties + r.runs : 1000.0 * r.empties + 40 * r.runs + open;
        };
        while (left()) {
            Deck d = base[rng() % base.size()]; Closure cur = closure(initialPosition(d), limit, 0); if (!cur.lost()) continue;
            double v = value(cur); int stale = 0;
            while (left() && stale < 3000) {
                Deck e = d; for (int s = 1 + int(rng() % 3); s--;) std::swap(e[rng() % 104], e[rng() % 104]);
                const Closure r = closure(initialPosition(e), limit, 0); ++stale;
                if (!r.lost()) continue;
                const double w = value(r); if (w < v) continue;
                if (w > v) stale = 0;
                d = e; v = w;
                std::lock_guard g(mu);
                if (v > top) { top = v; std::cout << goal << ' ' << v << " empties=" << r.empties << " runs=" << r.runs << " hidden=" << r.hidden << " stage=" << r.stage << " states=" << r.states << ' ' << deckText(d) << std::endl; }
            }
        }
    });
}
