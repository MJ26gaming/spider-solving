// component LIMIT < "id deck": size of a deal's reachable positions with NO pruning rule. Lists everything before the last stock row, then samples starting positions after it and lists all play from each one alone.
#include <algorithm>
#include <iostream>
#include <random>
#include <unordered_set>
#include "spider/closure.hpp"
#include "spider/deal.hpp"
using namespace spider;
int main(int, char** a) {
    const std::size_t limit = std::size_t(atoll(a[1])); const std::size_t samples = std::size_t(atoll(a[2])); std::string id, deck; static const EvalTables none = expandWeights(Weights{});
    while (std::cin >> id >> deck) {
        const auto p = initialPosition(parseDeck(deck)); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p);
        std::unordered_set<std::string> seen; std::vector<const std::string*> list, starts; Move mv[Board<>::kMaxMoves + 1]; Undo u;
        const auto visit = [&] { Packed s; b->saveCanonical(s); auto [it, fresh] = seen.emplace(reinterpret_cast<const char*>(&s), sizeof s); if (fresh) (b->dealt == 5 ? starts : list).push_back(&*it); };
        visit();
        for (std::size_t j = 0; j < list.size(); ++j) { Packed q; std::memcpy(&q, list[j]->data(), sizeof q); b->load(q); int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal(); for (int m = 0; m < n; ++m) { b->make(mv[m], u); visit(); b->unmake(u); } }
        std::mt19937 g(1); std::shuffle(starts.begin(), starts.end(), g); std::vector<std::size_t> z; std::size_t over = 0;
        for (std::size_t i = 0; i < std::min(samples, starts.size()); ++i) { Packed q; std::memcpy(&q, starts[i]->data(), sizeof q); const std::vector<Packed> one{q}; const auto r = closure(p, limit, 0, false, &one); over += !r.complete; z.push_back(r.states); }
        std::sort(z.begin(), z.end()); std::cout << id << " before " << list.size() << " starts " << starts.size() << " sampled " << z.size() << " over-limit " << over << " sizes:"; for (auto x : z) std::cout << ' ' << x; std::cout << std::endl;
    }
}
