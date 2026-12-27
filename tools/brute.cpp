// brute LOCALLIMIT THREADS < "id deck": complete play of a deal with NO pruning rule. All positions before the last stock row are listed together, then the play after it, in blocks of 16 starting positions (positions
// shared between blocks are counted more than once). Rests only on the move generator, full comparison of positions, and columns being interchangeable once the stock is used up.
#include <atomic>
#include <algorithm>
#include <iostream>
#include <mutex>
#include <thread>
#include <unordered_set>
#include "spider/closure.hpp"
#include "spider/deal.hpp"
using namespace spider;
int main(int, char** a) {
    const std::size_t local = std::size_t(atoll(a[1])); std::string id, deck;
    while (std::cin >> id >> deck) {
        const auto p = initialPosition(parseDeck(deck)); static const EvalTables none = expandWeights(Weights{}); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p);
        std::unordered_set<std::string> seen; std::vector<const std::string*> list, starts; Move mv[Board<>::kMaxMoves + 1]; Undo u; bool event = false;
        const auto visit = [&] { Packed s; b->saveCanonical(s); auto [it, fresh] = seen.emplace(reinterpret_cast<const char*>(&s), sizeof s); if (fresh) (b->dealt == 5 ? starts : list).push_back(&*it); };
        visit();
        for (std::size_t j = 0; j < list.size(); ++j) {
            Packed q; std::memcpy(&q, list[j]->data(), sizeof q); b->load(q); for (int c = 0; c < 10; ++c) event |= !b->len[c]; event |= b->done > 0;
            int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal(); for (int m = 0; m < n; ++m) { b->make(mv[m], u); visit(); b->unmake(u); }
        }
        std::atomic<std::size_t> next{0}, total{0}, ev{0}, over{0}, wins{0}, biggest{0}; std::atomic<int> em{0}, ru{0}, hid{99}; std::vector<std::jthread> pool;
        for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next.fetch_add(16)) < starts.size();) {
            std::vector<Packed> block; for (std::size_t j = i; j < std::min(i + 16, starts.size()); ++j) { Packed q; std::memcpy(&q, starts[j]->data(), sizeof q); block.push_back(q); }
            const Closure r = closure(p, local, 0, false, &block); total += r.states; over += !r.complete; wins += r.win; ev += r.empties || r.runs;
            const auto up = [](auto& x, auto v) { auto o = x.load(); while (o < v && !x.compare_exchange_weak(o, v)); }; std::cerr << i << "/" << starts.size() << " total " << total << " largest " << biggest << " unfinished " << over << std::endl; up(em, r.empties); up(ru, r.runs); up(biggest, r.states); int o = hid; while (o > r.hidden && !hid.compare_exchange_weak(o, r.hidden)); } });
        pool.clear();
        std::cout << id << (wins ? " WIN" : over ? " UNDECIDED" : " LOST") << " before-last-row=" << list.size() << " event-before=" << event << " starts=" << starts.size() << " after=" << total << " largest=" << biggest << " unfinished=" << over
                  << " blocks-with-event=" << ev << " most-empty=" << em << " most-runs=" << ru << " fewest-face-down=" << hid << std::endl;
    }
}
