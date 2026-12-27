// trysurv FILE WIDTH THREADS: beams from the last-stage positions that firstevent (MEMO, 6th argument FOLDER) could not condemn. Prints won positions. A win from one proves that the deal can be won, once a line to it is known.
#include <atomic>
#include <fstream>
#include <iostream>
#include <mutex>
#include <memory>
#include <sstream>
#include <thread>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
using namespace spider;
int main(int, char** a) {
    std::ifstream f(a[1]); std::string w, deck, l; f >> w >> deck; std::getline(f, l); std::getline(f, l); std::vector<std::string> at; while (std::getline(f, l)) at.push_back(l);
    const auto p = initialPosition(parseDeck(deck)); static const EvalTables none = expandWeights(Weights{}); std::atomic<std::size_t> next{0}, won{0}; std::atomic<int> runs{0}, empty{0}, hid{99}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < atoi(a[3]); ++t) pool.emplace_back([&] { auto b = std::make_unique<Board<>>(); b->init(p.stock, none); for (std::size_t i; (i = next++) < at.size();) {
        Packed s; std::memset(&s, 0, sizeof s); s.dealt = 5; int n = 0, c = 0; std::istringstream in(at[i]); for (std::string col; std::getline(in, col, '/'); ++c) { const auto bar = col.find('|'); s.hidden[c] = std::uint8_t(std::stoi(col.substr(0, bar))); for (std::size_t k = bar + 1; k + 1 < col.size(); k += 2) { s.cards[n++] = parseCard(col.substr(k, 2)); ++s.len[c]; } } s.done = std::uint8_t((104 - n) / 13);
        b->load(s); SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = atoi(a[2]); Limits lim; lim.seconds = 60; const auto r = solve(b->position(), cfg, lim); std::lock_guard g(mu); runs = std::max(runs.load(), r.stats.bestDone); empty = std::max(empty.load(), r.stats.maxEmpty); hid = std::min(hid.load(), r.stats.leastHidden); if (r.status == Status::SOLVED) { ++won; std::cout << "WON " << i << ' ' << at[i] << " | " << movesText(r.solution) << std::endl; } } });
    pool.clear(); std::cout << at.size() << " positions, won " << won << ", most empty columns " << empty << ", most runs " << runs << ", fewest face-down cards " << hid << std::endl;
}
