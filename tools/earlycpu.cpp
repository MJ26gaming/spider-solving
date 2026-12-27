// earlycpu SECONDS THREADS WIDTH [ROW=3] [SEED=1] [CAP=200000] < "id deck": early starts on the processor. Each deal gets one thread for SECONDS, listing of the early play included.
// Lists the play up to stock row ROW like tools/earlysplit (random part of at most CAP positions per stage), then runs a beam of width WIDTH from one random position after the other. Every win is replayed by the verifier.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/verifier.hpp"
using namespace spider;
using Clock = std::chrono::steady_clock;
struct N { std::int32_t parent; Move m; };
struct H { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
static std::string work(const std::string& id, const std::string& deck, double secs, int width, int row, std::uint64_t seed, std::size_t cap) {
    static const EvalTables none = expandWeights(Weights{}); const auto t0 = Clock::now(); const auto el = [&] { return std::chrono::duration<double>(Clock::now() - t0).count(); };
    std::mt19937_64 g(seed); const auto p = initialPosition(parseDeck(deck)); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Move mv[Board<>::kMaxMoves + 1]; Undo u;
    const auto text = [](const Packed& s) { return std::string(reinterpret_cast<const char*>(&s), sizeof s); }; const auto board = [](const std::string& s) { Packed q; std::memcpy(&q, s.data(), sizeof q); return q; };
    std::vector<N> node{{-1, {}}}; std::vector<std::pair<std::string, std::int32_t>> layer; { Packed s; b->saveCanonical(s); layer.push_back({text(s), 0}); }
    for (int stage = 0; stage < row; ++stage) {
        std::unordered_map<std::string, std::int32_t, H> seen, next; std::vector<std::pair<const std::string*, std::int32_t>> todo; std::shuffle(layer.begin(), layer.end(), g); bool cut = false;
        for (std::size_t i = 0; i < layer.size() && !cut; ++i) { auto [it, f] = seen.emplace(layer[i].first, layer[i].second); if (!f) continue; todo.assign(1, {&it->first, it->second});
            while (!todo.empty()) { if (seen.size() >= cap) { cut = true; break; }
                std::swap(todo[g() % todo.size()], todo.back()); const auto [s, at] = todo.back(); todo.pop_back(); const Packed here = board(*s); b->load(here);
                if (b->canDeal()) { b->make(Move::deal(), u); Packed w; b->saveCanonical(w); if (auto t = text(w); !next.contains(t)) { node.push_back({at, Move::deal()}); next.emplace(std::move(t), std::int32_t(node.size() - 1)); } b->unmake(u); }
                const int n = b->moves(mv, true); for (int j = 0; j < n; ++j) { b->make(mv[j], u); Packed w; b->saveCanonical(w); b->unmake(u); auto t = text(w); if (seen.contains(t)) continue; node.push_back({at, mv[j]}); auto [x, ok] = seen.emplace(std::move(t), std::int32_t(node.size() - 1)); todo.push_back({&x->first, x->second}); } } }
        layer.clear(); for (auto& [k, v] : next) layer.push_back({k, v}); std::sort(layer.begin(), layer.end());
    }
    const double listed = el(); std::shuffle(layer.begin(), layer.end(), g); long beams = 0; std::string line;
    for (std::size_t i = 0; !layer.empty() && el() < secs && line.empty(); ++i) {
        b->load(board(layer[i % layer.size()].first)); SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = width; if (i >= layer.size()) cfg.beam.noise = 40, cfg.beam.seed = seed + i; Limits lim; lim.seconds = secs - el(); const auto r = solve(b->position(), cfg, lim); ++beams;
        if (r.status == Status::SOLVED) { std::vector<Move> l; for (auto j = layer[i % layer.size()].second; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); l.insert(l.end(), r.solution.begin(), r.solution.end()); line = movesText(l); }
    }
    const bool ok = !line.empty() && verifySolution(deck, line).ok;
    return id + (line.empty() ? " open" : ok ? " WON" : " INVALID") + " s=" + std::to_string(el()) + " listing=" + std::to_string(listed) + " starts=" + std::to_string(layer.size()) + " beams=" + std::to_string(beams) + '\n' + (ok ? "LINE " + id + ' ' + line + '\n' : "");
}
int main(int argc, char** a) {
    const double secs = atof(a[1]); const int T = atoi(a[2]), width = atoi(a[3]), row = argc > 4 ? atoi(a[4]) : 3; const std::uint64_t seed = argc > 5 ? std::uint64_t(atoll(a[5])) : 1; const std::size_t cap = argc > 6 ? std::size_t(atoll(a[6])) : 200000;
    std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d);
    std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < T; ++t) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) { const auto r = work(in[i].first, in[i].second, secs, width, row, seed, cap); std::lock_guard g(mu); std::cout << r << std::flush; } });
}
