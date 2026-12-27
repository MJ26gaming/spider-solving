// support_try LIMIT < "id deck": the support rule on initial deals
#include <chrono>
#include <iostream>
#include "spider/deal.hpp"
#include "spider/support.hpp"
using namespace spider;
int main(int, char** a) {
    std::string id, d; const std::size_t lim = std::size_t(atoll(a[1]));
    while (std::cin >> id >> d) {
        const auto p = initialPosition(parseDeck(d)); const Card* col[10]; int len[10];
        for (int c = 0; c < 10; ++c) { col[c] = p.columns[c].data(); len[c] = int(p.columns[c].size()); }
        const auto t0 = std::chrono::steady_clock::now();
        const auto r = supportProof<10, 13>(col, len, p.stock.data(), 5, lim);
        std::cout << id << ' ' << (r.lost ? "LOST" : r.limit ? "limit" : "open") << ' ' << r.states << ' ' << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << '\n';
    }
}
