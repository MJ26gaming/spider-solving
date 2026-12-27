// Archive search with a choice of diversity measure: archive4 SECONDS BEAMWIDTH THREADS K MAXNODES SIG BIAS SEED SUPPORT < "id deck"
// SIG: which positions count as alike, at most K of each kind: r rank arrangement of the open sequences; s the same with suits; h face-down cards per column plus where aces, twos and
// kings lie; c coarse, only face-down cards per column, number of sequence breaks, movable runs, empty columns; x any of the four is enough to be kept.
// BIAS: beams start from the most advanced of BIAS random positions (empty columns, runs, uncovered cards); 1 is unbiased.
// SUPPORT: state limit of the support rule, applied to positions right after the last stock row and to every beam's starting position (0: off, same as archive3).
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
#include "spider/support.hpp"
#include "spider/verifier.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
struct Node { Packed s; std::int32_t parent; Move m; bool tried = false, expanded = false; };
struct Cell { std::map<int, std::vector<std::int32_t>> open[2]; long left = 0; std::vector<std::int32_t> all; long picks = 0; };
int main(int argc, char** a) {
    const double secs = atof(a[1]); const int width = atoi(a[2]), threads = atoi(a[3]), K = argc > 4 ? atoi(a[4]) : 2; const std::size_t maxNodes = argc > 5 ? std::size_t(atoll(a[5])) : 20000000;
    const char sigs = argc > 6 ? *a[6] : 'r'; const int bias = argc > 7 ? atoi(a[7]) : 1; const unsigned seed = argc > 8 ? unsigned(atoi(a[8])) : 1; const std::size_t support = argc > 9 ? std::size_t(atoll(a[9])) : 0;
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto el = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
        const auto p = initialPosition(parseDeck(d));
        auto b = std::make_unique<Board<>>(); b->init(p.stock, kNoWeights); b->load(p);
        std::vector<Node> node; std::unordered_set<std::uint64_t> seen; std::unordered_map<std::uint64_t, int> per; std::map<std::uint32_t, Cell> cells;
        int maxEmpty = 0, leastHidden = 99, maxRuns = 0, firstEvent = -1; std::size_t perStage[6] = {}, stuck = 0, dropped = 0, rootsLost = 0;
        const auto hopeless = [&](const Packed& s) { const Card* col[10]; int len[10], at = 0; for (int c = 0; c < 10; ++c) { col[c] = reinterpret_cast<const Card*>(s.cards) + at; len[c] = s.len[c]; at += s.len[c]; } return supportProof<10, 13>(col, len, p.stock.data() + s.dealt * 10, 5 - s.dealt, support).lost; };
        const auto visit = [&](std::int32_t parent, Move m) {
            Packed s; b->save(s);
            std::uint64_t h = 0; { std::uint64_t w[16]; std::memcpy(w, &s, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; }
            if (!seen.insert(h).second) return;
            const std::uint64_t base = b->dealt + 8 * b->done; std::uint64_t sg[4] = {base, base ^ 0x1111, base ^ 0x2222, base ^ 0x3333}; int seg = 0, hid = 0, empty = 0, low = 99, runs = 0;
            const bool fixed = b->dealsLeft();  // column order is irrelevant once the stock is gone
            const auto mixIn = [&](std::uint64_t& x, std::uint64_t q) { x = fixed ? mix64(x ^ q) + 0x9e37 : x + mix64(q); };
            for (int c = 0; c < 10; ++c) {
                const int t = b->hidden[c], n = b->len[c]; hid += t; empty += !n;
                int e = n; while (e - 1 > t && rankOf(b->card[c][e - 2]) == rankOf(b->card[c][e - 1]) + 1) --e;
                std::uint64_t q = std::uint64_t(t + 64), v = q + 1, key = q + 2; for (int i = t; i < e; ++i) q = mix64(q ^ std::uint64_t(rankOf(b->card[c][i])));
                for (int i = t; i < n; ++i) { const Card k = b->card[c][i]; v = mix64(v ^ k); if (rankOf(k) <= 2 || rankOf(k) == 13) key = mix64(key ^ std::uint64_t(k + 256 * (i - t))); }
                int own = 5 * t, breaks = 0; for (int i = t; i < n; ++i) { const bool br = i == t || b->card[c][i - 1] != b->card[c][i] + 1; seg += br; breaks += br; own += 3 * br; }
                runs += n && b->run[c][n - 1] > 1;
                mixIn(sg[0], q); mixIn(sg[1], v); mixIn(sg[2], key); mixIn(sg[3], std::uint64_t(t * 16 + std::min(breaks, 15)));
                if (n && !(n == 1 && rankOf(b->card[c][0]) == 13)) low = std::min(low, own);
            }
            sg[3] = mix64(sg[3] ^ std::uint64_t(runs * 16 + empty));
            bool fresh = false;
            for (int k = 0; k < 4; ++k) if (sigs == 'x' || sigs == "rshc"[k]) fresh |= ++per[mix64(sg[k])] <= K;
            if (!fresh) return;
            if (!empty) {
                const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
                if (provablyStuck<10, 13>(col, len, p.stock.data() + b->dealt * 10, b->dealsLeft())) { ++stuck; return; }
            }
            if (support && m.isDeal() && !b->dealsLeft() && hopeless(s)) { ++dropped; return; }
            ++perStage[b->dealt]; maxEmpty = std::max(maxEmpty, empty); leastHidden = std::min(leastHidden, hid); maxRuns = std::max(maxRuns, int(b->done));
            if (firstEvent < 0 && (empty || b->done)) firstEvent = b->dealt;
            auto& cell = cells[std::uint32_t(b->dealt << 16 | hid << 8 | empty << 4 | b->done)];
            cell.open[0][seg].push_back(std::int32_t(node.size())); cell.open[1][low * 4 + seg].push_back(std::int32_t(node.size())); ++cell.left; cell.all.push_back(std::int32_t(node.size()));
            node.push_back({s, parent, m});
        };
        visit(-1, {});
        std::mt19937 rng(seed); std::vector<Move> line; std::size_t beams = 0; bool won = false; Stats best; best.leastHidden = 99;
        const auto explore = [&] {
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
        };
        if (!width) {  // explore only, then print THREADS starting lines per deal for the GPU beam: "id#k deck moves"
            while (el() < secs && node.size() < maxNodes) explore();
            std::vector<Cell*> good; for (auto& [k, c] : cells) if ((k >> 4 & 15) || (k & 15)) good.push_back(&c);
            if (good.empty()) for (auto& [k, c] : cells) if (int(k >> 16) >= 3) good.push_back(&c);
            std::unordered_set<std::int32_t> used;
            for (int t = 0, tries = 0; t < threads && tries < 20 * threads && !good.empty(); ++tries) {
                std::int32_t i = -1; int bv = -1 << 30;
                for (int z = 0; z < bias; ++z) { Cell* c = good[rng() % good.size()]; const auto k = c->all[rng() % c->all.size()]; const Packed& w = node[std::size_t(k)].s; int v = 40 * w.done; for (int y = 0; y < 10; ++y) v += 12 * !w.len[y] - 2 * w.hidden[y]; v -= 6 * w.dealt; if (v > bv) bv = v, i = k; }
                if (!used.insert(i).second) continue;
                if (support && hopeless(node[std::size_t(i)].s)) { ++rootsLost; continue; }
                std::vector<Move> l; for (auto j = i; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end());
                auto x = movesText(l); std::replace(x.begin(), x.end(), ' ', ','); std::cout << id << '#' << t++ << ' ' << d << ' ' << x << '\n';
            }
            std::cout.flush(); continue;
        }
        while (!won && el() < secs) {
            explore();
            // beams from the archive: random cells after the first event, else any cell
            std::vector<std::int32_t> roots; std::vector<Cell*> good;
            for (auto& [k, c] : cells) if ((k >> 4 & 15) || (k & 15)) good.push_back(&c);
            if (good.empty()) { if (node.size() >= maxNodes) break; continue; }
            for (int t = 0; t < 8 * threads; ++t) { std::int32_t i = -1; int bv = -1 << 30;
                for (int z = 0; z < bias; ++z) { Cell* c = good[rng() % good.size()]; const auto k = c->all[rng() % c->all.size()]; const Packed& w = node[std::size_t(k)].s; int v = 40 * w.done; for (int y = 0; y < 10; ++y) v += 12 * !w.len[y] - 2 * w.hidden[y]; v -= 6 * w.dealt; if (v > bv) bv = v, i = k; }
                 if (!node[std::size_t(i)].tried) { node[std::size_t(i)].tried = true; if (support && hopeless(node[std::size_t(i)].s)) ++rootsLost; else roots.push_back(i); } }
            std::atomic<std::size_t> next{0}; std::atomic<bool> stop{false}; std::mutex mu;
            std::vector<std::jthread> pool;
            for (int k = 0; k < threads; ++k) pool.emplace_back([&] {
                auto q = std::make_unique<Board<>>(); q->init(p.stock, kNoWeights);
                SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = width; Limits lim; lim.seconds = 60; lim.stop = &stop;
                for (std::size_t i; !stop && (i = next++) < roots.size();) {
                    q->load(node[std::size_t(roots[i])].s);
                    const auto r = solve(q->position(), cfg, lim);
                    std::lock_guard g(mu); ++beams;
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
        const bool ok = won && verifySolution(d, movesText(line)).ok;
        std::cout << id << (won ? ok ? " WON" : " INVALID" : " open") << " s=" << el() << " states=" << node.size() << " stuck=" << stuck << " cells=" << cells.size() << " beams=" << beams << " condemned-starts=" << rootsLost << " condemned-last-row=" << dropped << " first-event-stage=" << firstEvent
                  << " max-empty=" << std::max(maxEmpty, best.maxEmpty) << " least-hidden=" << std::min(leastHidden, best.leastHidden) << " max-runs=" << std::max(maxRuns, best.bestDone) << " by-stage=";
        for (auto x : perStage) std::cout << x << ',';
        std::cout << std::endl;
        if (ok) std::cout << "LINE " << id << ' ' << movesText(line) << std::endl;
    }
}
