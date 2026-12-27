// suffix_check PER THREADS SEED < "id deck moves" (verified wins): from PER random positions of every line, convert the position in four ways (Position, its text, Packed, Position with the shortened stock), play the rest of the line on a fresh board
// and on the reference engine, and require a recognised win each time. Every load and save also checks tableau + stock + 13 * completed runs == 104.
#include <atomic>
#include <iostream>
#include <random>
#include <thread>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
using namespace spider;
int main(int, char** a) {
    static const EvalTables none = expandWeights(Weights{}); std::vector<std::string> in; for (std::string l; std::getline(std::cin, l);) in.push_back(l);
    std::atomic<std::size_t> next{0}, bad{0}; std::atomic<long> n[8] = {}; std::vector<std::jthread> pool;
    for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { auto b = std::make_unique<Board<>>(), f = std::make_unique<Board<>>(); Undo u; for (std::size_t i; (i = next++) < in.size();) {
        std::mt19937_64 g(i * 7919 + std::uint64_t(atoi(a[3]))); const auto x = in[i].find(' '), y = in[i].find(' ', x + 1); const auto p = initialPosition(parseDeck(in[i].substr(x + 1, y - x - 1))); const auto line = parseMoves(in[i].substr(y + 1));
        for (int t = 0; t < atoi(a[1]); ++t) { try {
            const std::size_t at = g() % line.size(); b->init(p.stock, none); b->load(p); for (std::size_t j = 0; j < at; ++j) b->make(line[j], u);
            ++n[b->done]; const auto q = b->position(); Packed s; b->save(s); bool ok = true;
            for (int way = 0; way < 4; ++way) { const auto r = way == 1 ? Position::parse(q.text()) : q; f->init(way == 3 ? r.stock : p.stock, none); if (way == 2) f->load(s); else f->load(r); for (std::size_t j = at; j < line.size(); ++j) f->make(line[j], u); ok &= f->done == 8; }
            ReferenceGame h(q); for (std::size_t j = at; j < line.size(); ++j) h.apply(line[j]); ok &= h.won(); bad += !ok;
        } catch (const std::exception& e) { if (!bad++) std::cout << in[i].substr(0, x) << ' ' << e.what() << std::endl; } } } });
    pool.clear(); long all = 0; std::cout << "lines " << in.size() << ", positions by completed runs 0..7:"; for (auto& v : n) { std::cout << ' ' << v; all += v; } std::cout << ", total " << all << ", failures " << bad << std::endl; return bad > 0;
}
