// lineloss LIMIT THREADS < "id deck moves": the support rule with the order rule on every position of each line. Prints per position: X proven that this POSITION cannot be won, . not excluded, ? limit reached. Says nothing about the deal unless the first position is X.
#include <iostream>
#include <memory>
#include <sstream>
#include <thread>
#include <atomic>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/support.hpp"
using namespace spider;
int main(int, char** a) {
    static const EvalTables none = expandWeights(Weights{}); const std::size_t lim = std::size_t(atoll(a[1]));
    for (std::string l; std::getline(std::cin, l);) {
        std::istringstream s(l); std::string id, d, mv; s >> id >> d; std::getline(s, mv); const auto p = initialPosition(parseDeck(d)); const auto line = parseMoves(mv); std::vector<Packed> at; auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Undo u; { Packed k; b->save(k); at.push_back(k); for (Move m : line) { b->make(m, u); b->save(k); at.push_back(k); } }
        std::string out(at.size(), ' '); std::atomic<std::size_t> next{0}; std::vector<std::jthread> pool;
        for (int t = 0; t < atoi(a[2]); ++t) pool.emplace_back([&] { auto q = std::make_unique<Board<>>(); q->init(p.stock, none); for (std::size_t i; (i = next++) < at.size();) { q->load(at[i]); const Card* c[10]; int n[10]; for (int k = 0; k < 10; ++k) c[k] = q->card[k], n[k] = q->len[k]; const auto r = supportProof<10, 13>(c, n, p.stock.data() + 10 * q->dealt, q->dealsLeft(), lim, q->hidden); out[i] = r.lost ? 'X' : r.limit ? '?' : '.'; } });
        pool.clear(); std::cout << id << ' ' << out << std::endl;
    }
}
