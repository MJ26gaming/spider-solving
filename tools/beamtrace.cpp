// beamtrace WIDTH PER_DEAL THREADS < "deal#pool.. deck moves": how much do the beams from several starts of one deal overlap? Built from a copy of core/src/search.cpp with one line that reports every kept position (data flow unchanged).
// Lines of one group (text before '_' or the end of the pool name) must be adjacent: id = DEAL:POOL. Output per group: starts, kept positions, distinct ones, mean share of the smaller set that two beams have in common.
#include <algorithm>
#include <atomic>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_set>
#include <vector>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
using namespace spider;
static thread_local std::vector<std::uint64_t>* sink = nullptr;
void traceHook(unsigned long long h) { if (sink) sink->push_back(h); }
int main(int, char** a) {
    const int width = atoi(a[1]); const std::size_t per = std::size_t(atoi(a[2])); const int T = atoi(a[3]); std::map<std::string, std::vector<std::pair<std::string, std::string>>> in;
    for (std::string i, d, m; std::cin >> i >> d >> m;) { std::replace(m.begin(), m.end(), ',', ' '); auto& v = in[i]; if (v.size() < per) v.push_back({d, m}); }
    std::vector<std::string> names; for (auto& [k, v] : in) names.push_back(k); std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool; std::cout << "group\tstarts\twon\tkept\tdistinct\toverlap\n";
    for (int t = 0; t < T; ++t) pool.emplace_back([&] { const EvalTables w = expandWeights(defaultWeights()); for (std::size_t i; (i = next++) < names.size();) { const auto& v = in[names[i]]; std::vector<std::vector<std::uint64_t>> S; int won = 0;
        for (auto& [d, m] : v) { const auto p = initialPosition(parseDeck(d)); auto b = std::make_unique<Board<>>(); b->init(p.stock, w); b->load(p); Undo u; for (auto x : parseMoves(m)) b->make(x, u); std::vector<std::uint64_t> s; sink = &s; SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = width; Limits lim; lim.seconds = 60; won += solve(b->position(), cfg, lim).status == Status::SOLVED; sink = nullptr; std::sort(s.begin(), s.end()); s.erase(std::unique(s.begin(), s.end()), s.end()); S.push_back(std::move(s)); }
        std::vector<std::uint64_t> all; std::size_t kept = 0; double o = 0; int n = 0; for (auto& s : S) { kept += s.size(); all.insert(all.end(), s.begin(), s.end()); } std::sort(all.begin(), all.end()); all.erase(std::unique(all.begin(), all.end()), all.end());
        for (std::size_t x = 0; x < S.size(); ++x) for (std::size_t y = 0; y < x; ++y) { std::vector<std::uint64_t> c; std::set_intersection(S[x].begin(), S[x].end(), S[y].begin(), S[y].end(), std::back_inserter(c)); o += double(c.size()) / double(std::max<std::size_t>(1, std::min(S[x].size(), S[y].size()))); ++n; }
        std::lock_guard g(mu); std::cout << names[i] << '\t' << S.size() << '\t' << won << '\t' << kept << '\t' << all.size() << '\t' << (n ? o / n : 0) << std::endl; } });
}
