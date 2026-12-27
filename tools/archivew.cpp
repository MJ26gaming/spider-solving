// archive.cpp with one addition: the moves to every record (most empty columns, most completed runs) are kept, checked by the verifier's reference engine and printed as "id E<n> moves" / "id R<n> moves".
// The search makes the same decisions in the same order as the original. Usage: archivew SECONDS BEAMWIDTH THREADS [K] [MAXNODES] < "id deck"
// Positions are filed in cells (stock stage, hidden cards left, empty columns, completed runs), at most K per rank signature. Expansion picks cells at random and
// prefers tidy positions, or positions with one column nearly cleared; positions proven stuck are dropped. In turns, ordinary beams try to win from positions sampled from cells reached after the first emptied column.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "spider/board.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/stuck.hpp"
#include "spider/verifier.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
struct Node { Packed s; std::int32_t parent; Move m; bool tried = false, expanded = false; };
struct Cell { std::map<int, std::vector<std::int32_t>> open[2]; long left = 0; std::vector<std::int32_t> all; long picks = 0; };
int main(int argc, char** a) {
    const double secs = atof(a[1]); const int width = atoi(a[2]), threads = atoi(a[3]), K = argc > 4 ? atoi(a[4]) : 2; const std::size_t maxNodes = argc > 5 ? std::size_t(atoll(a[5])) : 20000000;
    const bool target = argc > 6;  // 6th argument "target": each input line also holds the positions and beams of an earlier run; continue until both are reached
    std::string id, d; std::size_t wantNodes = 0, wantBeams = 0;
    while (std::cin >> id >> d && (!target || std::cin >> wantNodes >> wantBeams)) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto el = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
        const auto p = initialPosition(parseDeck(d));
        auto b = std::make_unique<Board<>>(); b->init(p.stock, kNoWeights); b->load(p);
        std::vector<Node> node; std::unordered_set<std::uint64_t> seen; std::unordered_map<std::uint64_t, int> per; std::map<std::uint32_t, Cell> cells;
        int maxEmpty = 0, leastHidden = 99, maxRuns = 0, firstEvent = -1; std::size_t perStage[6] = {}, stuck = 0; std::int32_t atEmpty[11] = {}, atRun[9] = {}; std::vector<Move> beamEmpty[11], beamRun[9];
        const auto visit = [&](std::int32_t parent, Move m) {
            Packed s; b->save(s);
            std::uint64_t h = 0; { std::uint64_t w[16]; std::memcpy(w, &s, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; }
            if (!seen.insert(h).second) return;
            std::uint64_t sig = b->dealt + 8 * b->done; int seg = 0, hid = 0, empty = 0, low = 99;
            for (int c = 0; c < 10; ++c) {
                const int t = b->hidden[c], n = b->len[c]; hid += t; empty += !n;
                int e = n; while (e - 1 > t && rankOf(b->card[c][e - 2]) == rankOf(b->card[c][e - 1]) + 1) --e;
                std::uint64_t q = std::uint64_t(t + 64); for (int i = t; i < e; ++i) q = mix64(q ^ std::uint64_t(rankOf(b->card[c][i])));
                sig = b->dealsLeft() ? mix64(sig ^ q) : sig + mix64(q);  // column order is irrelevant once the stock is gone
                int own = 5 * t; for (int i = t; i < n; ++i) { const bool br = i == t || b->card[c][i - 1] != b->card[c][i] + 1; seg += br; own += 3 * br; }
                if (n && !(n == 1 && rankOf(b->card[c][0]) == 13)) low = std::min(low, own);
            }
            if (++per[sig] > K) return;
            if (!empty) {
                const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
                if (provablyStuck<10, 13>(col, len, p.stock.data() + b->dealt * 10, b->dealsLeft())) { ++stuck; return; }
            }
            if (empty && !atEmpty[empty]) atEmpty[empty] = std::int32_t(node.size()); if (b->done && !atRun[b->done]) atRun[b->done] = std::int32_t(node.size());
            ++perStage[b->dealt]; maxEmpty = std::max(maxEmpty, empty); leastHidden = std::min(leastHidden, hid); maxRuns = std::max(maxRuns, int(b->done));
            if (firstEvent < 0 && (empty || b->done)) firstEvent = b->dealt;
            auto& cell = cells[std::uint32_t(b->dealt << 16 | hid << 8 | empty << 4 | b->done)];
            cell.open[0][seg].push_back(std::int32_t(node.size())); cell.open[1][low * 4 + seg].push_back(std::int32_t(node.size())); ++cell.left; cell.all.push_back(std::int32_t(node.size()));
            node.push_back({s, parent, m});
        };
        visit(-1, {});
        std::mt19937 rng(1); std::vector<Move> line; std::size_t beams = 0; bool won = false; Stats best; best.leastHidden = 99;
        while (!won && el() < secs && (!target || node.size() < wantNodes || beams < wantBeams)) {
            for (int round = 0; round < 400 && node.size() < maxNodes; ++round) {
                // choose a cell: the least picked of a few random open ones
                Cell* pick = nullptr;
                for (int t = 0; t < 6; ++t) { auto it = cells.begin(); std::advance(it, rng() % cells.size()); if (it->second.left && (!pick || it->second.picks < pick->picks)) pick = &it->second; }
                if (!pick) continue;
                ++pick->picks;
                auto& open = pick->open[rng() & 1];
                for (int burst = 0; burst < 64 && !open.empty(); ++burst) {
                    auto it = open.begin(); auto& v = it->second; const std::size_t j = rng() % v.size(); const auto i = v[j]; v[j] = v.back(); v.pop_back(); if (v.empty()) open.erase(it);
                    if (node[std::size_t(i)].expanded) { --burst; continue; }
                    node[std::size_t(i)].expanded = true; --pick->left;
                    b->load(Packed(node[std::size_t(i)].s)); Undo u; Move mv[Board<>::kMaxMoves + 1]; int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal();
                    for (int m = 0; m < n; ++m) { b->make(mv[m], u); visit(i, mv[m]); b->unmake(u); }
                }
            }
            // beams from the archive: random cells after the first event, else any cell
            std::vector<std::int32_t> roots; std::vector<Cell*> good;
            for (auto& [k, c] : cells) if ((k >> 4 & 15) || (k & 15)) good.push_back(&c);
            if (good.empty()) { if (node.size() >= maxNodes) break; continue; }
            for (int t = 0; t < 8 * threads; ++t) { Cell* c = good[rng() % good.size()]; const auto i = c->all[rng() % c->all.size()]; if (!node[std::size_t(i)].tried) { node[std::size_t(i)].tried = true; roots.push_back(i); } }
            std::atomic<std::size_t> next{0}; std::atomic<bool> stop{false}; std::mutex mu;
            std::vector<std::jthread> pool;
            for (int k = 0; k < threads; ++k) pool.emplace_back([&] {
                auto q = std::make_unique<Board<>>(); q->init(p.stock, kNoWeights);
                SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = width; Limits lim; lim.seconds = 60; lim.stop = &stop;
                for (std::size_t i; !stop && (i = next++) < roots.size();) {
                    q->load(node[std::size_t(roots[i])].s);
                    const auto r = solve(q->position(), cfg, lim);
                    std::lock_guard g(mu); ++beams;
                    const auto full = [&](const std::vector<Move>& tail) { std::vector<Move> l; for (auto j = roots[i]; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); l.insert(l.end(), tail.begin(), tail.end()); return l; };
                    if (const int e = r.stats.maxEmpty; e && !r.stats.emptyLine.empty() && beamEmpty[e].empty()) beamEmpty[e] = full(r.stats.emptyLine);
                    if (const int n = r.stats.bestDone + node[std::size_t(roots[i])].s.done; r.stats.bestDone && !r.stats.runLine.empty() && beamRun[n].empty()) beamRun[n] = full(r.stats.runLine);
                    best.maxEmpty = std::max(best.maxEmpty, r.stats.maxEmpty); best.leastHidden = std::min(best.leastHidden, r.stats.leastHidden); best.bestDone = std::max(best.bestDone, r.stats.bestDone);
                    if (r.status == Status::SOLVED && !won) {
                        won = true; stop = true;
                        for (auto j = roots[i]; j > 0; j = node[std::size_t(j)].parent) line.push_back(node[std::size_t(j)].m);
                        std::reverse(line.begin(), line.end()); line.insert(line.end(), r.solution.begin(), r.solution.end());
                    }
                }
            });
            pool.clear();
        }
        const auto out = [&](char k, int n, std::int32_t at, const std::vector<Move>& other) {
            std::vector<Move> l; if (at) { for (auto j = at; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); } else l = other;
            if (!l.empty()) std::cout << id << ' ' << k << n << ' ' << movesText(l) << '\n'; };
        for (int n = 1; n <= 10; ++n) out('E', n, atEmpty[n], beamEmpty[n]);
        for (int n = 1; n <= 8; ++n) out('R', n, atRun[n], beamRun[n]);
        const bool ok = won && verifySolution(d, movesText(line)).ok;
        std::cout << id << (won ? ok ? " WON" : " INVALID" : " open") << " s=" << el() << " states=" << node.size() << " stuck=" << stuck << " cells=" << cells.size() << " beams=" << beams << " first-event-stage=" << firstEvent
                  << " max-empty=" << std::max(maxEmpty, best.maxEmpty) << " least-hidden=" << std::min(leastHidden, best.leastHidden) << " max-runs=" << std::max(maxRuns, best.bestDone) << " by-stage=";
        for (auto x : perStage) std::cout << x << ',';
        std::cout << std::endl;
        if (ok) std::cout << "LINE " << id << ' ' << movesText(line) << std::endl;
    }
}
