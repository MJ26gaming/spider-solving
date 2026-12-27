// What stands between a deal and its first empty column: explain < "id deck"
// For every number of stock rows k = 0..5: can the relaxed games of the structural and chain rules empty a column (or finish a run) before deal k+1?
// The first k where neither rule excludes it is a proven lower bound for the stage of the first event. For deals lost by the structural rule,
// lists per column the lowest movable depth and the frozen card that blocks it, with the rank it would need.
#include <iostream>
#include "spider/chain.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
int main(int argc, char** a) {
    const std::size_t limit = argc > 1 ? std::size_t(atoll(a[1])) : 200000;
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto p = initialPosition(parseDeck(d));
        const Card* col[10]; int len[10];
        for (int c = 0; c < 10; ++c) { col[c] = p.columns[c].data(); len[c] = int(p.columns[c].size()); }
        int s = 0, ch = 0;
        while (s <= 5 && provablyStuck<10, 13>(col, len, p.stock.data(), s)) ++s;
        for (ch = s; ch <= 5 && chainProof<10, 13>(col, len, p.stock.data(), ch, limit).unwinnable; ++ch) {}
        // cards of the deal the structural relaxation can move with k rows
        std::cout << id << " structural-earliest=" << s << " chain-earliest=" << ch << (s > 5 ? " LOST" : "");
        if (s > 5) {
            static bool moved[10][112]; for (auto& r : moved) for (auto& x : r) x = false;
            provablyStuck<10, 13>(col, len, p.stock.data(), 5, moved);
            std::uint32_t avail = 0;  // ranks that ever offer a landing place
            int frozen = 0;
            for (int c = 0; c < 10; ++c) {
                std::vector<Card> full(p.columns[c].begin(), p.columns[c].end()); for (int r = 0; r < 5; ++r) full.push_back(p.stock[std::size_t(r * 10 + c)]);
                for (std::size_t i = 0; i < full.size(); ++i) { if (moved[c][i]) avail |= 1u << rankOf(full[i]); else { ++frozen; } }
                std::string stay; for (std::size_t i = 0; i < full.size(); ++i) if (!moved[c][i]) stay += "A23456789TJQK"[rankOf(full[i]) - 1], stay += "CDHS"[suitOf(full[i])], stay += i < std::size_t(len[c]) ? "" : "*", stay += ' ';
                std::cout << "\n  column " << c << " never moves (bottom to top, * = from the stock): " << stay;
            }
            std::cout << "\n  frozen cards " << frozen << " of 104; ranks of movable cards:"; for (int r = 1; r <= 13; ++r) if (avail >> r & 1) std::cout << ' ' << "A23456789TJQK"[r - 1];
        }
        std::cout << std::endl;
    }
}
