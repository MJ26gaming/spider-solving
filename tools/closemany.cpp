// closemany LIMIT SUPPORT THREADS < "id deck": complete listing of many deals, each with a small limit. Prints every deal that closes, and those that met an event before the limit.
#include <atomic>
#include <iostream>
#include <mutex>
#include <thread>
#include "spider/closure.hpp"
#include "spider/deal.hpp"
using namespace spider;
int main(int, char** a) {
    const std::size_t limit = std::size_t(atoll(a[1])), support = std::size_t(atoll(a[2])); std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d);
    std::atomic<std::size_t> next{0}, closed{0}, event{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int k = 0; k < atoi(a[3]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) {
        const auto r = closure(initialPosition(parseDeck(in[i].second)), limit, support); const bool ev = r.empties || r.runs; closed += r.lost(); event += ev;
        if (r.complete || r.win || ev) { std::lock_guard g(mu); std::cout << in[i].first << (r.win ? " WIN" : r.lost() ? " LOST" : " LIMIT") << " states=" << r.states << " empties=" << r.empties << " runs=" << r.runs << " hidden=" << r.hidden << " stage=" << r.stage << ' ' << in[i].second << std::endl; } } });
    pool.clear(); std::cerr << in.size() << " deals, closed " << closed << ", met an event " << event << std::endl;
}
