// chain_try MAXSTATES < lines "id deck"
#include <chrono>
#include <iostream>
#include "spider/capacity.hpp"
#include "spider/chain.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
int main(int, char** a) {
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto p = initialPosition(parseDeck(d));
        const Card* col[10]; int len[10];
        for (int c = 0; c < 10; ++c) { col[c] = p.columns[c].data(); len[c] = int(p.columns[c].size()); }
        const auto t = std::chrono::steady_clock::now();
        const bool st = provablyStuck<10, 13>(col, len, p.stock.data(), 5);
        const auto r = chainProof<10, 13>(col, len, p.stock.data(), 5, std::size_t(atoll(a[1])));
        std::cout << id << " structural=" << st << " chain=" << (r.unwinnable ? "LOST" : r.limit ? "limit" : "event-possible") << " states=" << r.states << " deals=" << r.stage
                  << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() << std::endl;
    }
}
