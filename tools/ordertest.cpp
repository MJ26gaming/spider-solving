// ordertest THREADS < "id deck [moves]": applies the structural rule with the order rule (support.hpp, noEvent) and without it to the first position; with moves, to every position of the line up to its first event, and the full support rule to later ones.
// Prints condemned first positions, and VIOLATION for any condemned position from which the line goes on to an event (or to a win).
#include <atomic>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
#include "spider/support.hpp"
using namespace spider;
int main(int, char** a) {
    std::mutex in, out; std::atomic<long> deals{0}, order{0}, old{0}, positions{0}, bad{0}, supported{0}; static const EvalTables none = expandWeights(Weights{}); std::vector<std::jthread> pool;
    for (int t = 0; t < atoi(a[1]); ++t) pool.emplace_back([&] { auto b = std::make_unique<Board<>>(); std::vector<std::string> lot; for (;;) {
        lot.clear(); { std::lock_guard g(in); std::string l; while (lot.size() < 200 && std::getline(std::cin, l)) lot.push_back(l); } if (lot.empty()) return;
        for (auto& l : lot) { std::istringstream s(l); std::string id, d, mv; s >> id >> d; std::getline(s, mv); const auto p = initialPosition(parseDeck(d)); b->init(p.stock, none); b->load(p); ++deals;
            const auto rule = [&](bool ord, std::size_t lim) { const Card* c[10]; int n[10]; for (int i = 0; i < 10; ++i) c[i] = b->card[i], n[i] = b->len[i]; return supportProof<10, 13>(c, n, p.stock.data() + 10 * b->dealt, b->dealsLeft(), lim, ord ? b->hidden : nullptr); };
            const auto r = rule(true, 1); const bool condemned = r.lost && r.states == 1; const Card* c[10]; int n[10]; for (int i = 0; i < 10; ++i) c[i] = b->card[i], n[i] = b->len[i]; const bool was = provablyStuck<10, 13>(c, n, p.stock.data(), 5); order += condemned; old += was;
            if (condemned) { std::lock_guard g(out); std::cout << id << (was ? " both" : " order-rule-only") << std::endl; } if (was && !condemned) { std::lock_guard g(out); std::cout << id << " ONLY-OLD-RULE" << std::endl; }
            std::istringstream m(mv); std::vector<Move> line = parseMoves(mv); std::vector<char> lost; std::vector<Packed> pos; int event = -1; Undo u; 
            for (std::size_t i = 0; i < line.size(); ++i) { const auto q = rule(true, event < 0 ? 1 : 300); const bool l2 = q.lost && (event >= 0 || q.states == 1); ++positions; supported += event >= 0; if (l2) { ++bad; std::lock_guard g(out); std::cout << id << " VIOLATION before move " << i + 1 << std::endl; } b->make(line[i], u); if (event < 0) { bool e = b->done; for (int k = 0; k < 10; ++k) e |= !b->len[k]; if (e) event = int(i); } }
        } } });
    pool.clear(); std::cout << "deals " << deals << " condemned: with order rule " << order << ", old rule " << old << "; line positions " << positions << " (after the first event " << supported << "), violations " << bad << std::endl;
}
