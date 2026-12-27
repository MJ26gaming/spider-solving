// Two-objective search: (1) reach many different first empty columns (or completed runs), (2) win from there with the ordinary beam.
// twophase K MAXSTATES SECONDS EVENTS BEAMWIDTH THREADS < "id deck"
// Best-first on real positions with at most K positions kept per abstract signature (unmoved cards + frozen chains, suits of loose cards ignored).
#include <chrono>
#include <iostream>
#include <memory>
#include <atomic>
#include <mutex>
#include <thread>
#include <algorithm>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/verifier.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
struct Node { Packed s; std::int32_t parent; Move m; };
int main(int, char** a) {
    const int K = atoi(a[1]); const std::size_t limit = std::size_t(atoll(a[2])); const double secs = atof(a[3]); const std::size_t maxEvents = std::size_t(atoll(a[4])); const int width = atoi(a[5]), threads = atoi(a[6]);
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto el = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
        const auto p = initialPosition(parseDeck(d));
        auto b = std::make_unique<Board<>>(); b->init(p.stock, kNoWeights); b->load(p);
        std::vector<Node> node; std::unordered_set<std::uint64_t> seen; std::unordered_map<std::uint64_t, int> per;
        std::vector<std::vector<std::int32_t>> bucket(400);
        std::size_t perStage[6] = {}; int minUnmoved = 99, leastHidden = 99; std::vector<Node> events; std::unordered_map<std::uint64_t, int> evPer; std::size_t evSeen = 0; int evStage[6] = {}, evRun = 0;
        const auto prefix = [&](int c) { const auto& o = p.columns[c]; int t = 0; while (t < 6 && t < int(o.size()) && t < b->len[c] && b->card[c][t] == o[t]) ++t; return t; };
        const auto visit = [&](std::int32_t parent, Move m) {
            Packed s; b->save(s);
            std::uint64_t h = 0; { std::uint64_t w[16]; std::memcpy(w, &s, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; }
            if (!seen.insert(h).second) return;
            std::uint64_t sig = b->dealt; int best = 99, sum = 0, hid = 0;
            for (int c = 0; c < 10; ++c) {
                const int t = prefix(c), n = b->len[c];
                int e = n; while (e - 1 > t - 1 && e >= 2 && rankOf(b->card[c][e - 2]) == rankOf(b->card[c][e - 1]) + 1) --e;  // drop the active chain
                sig = mix64(sig ^ std::uint64_t(t + 64)); for (int i = t; i < e; ++i) sig = mix64(sig ^ std::uint64_t(rankOf(b->card[c][i])));
                int seg = 1; for (int i = 1; i < n; ++i) seg += b->card[c][i - 1] != b->card[c][i] + 1;  // suited groups to remove
                best = std::min(best, seg); sum += seg; hid += std::max(0, t - 1);
                minUnmoved = std::min(minUnmoved, t);
            }
            leastHidden = std::min(leastHidden, hid);
            if (++per[sig] > K) return;
            const int score = std::clamp(best * 12 + sum + 3 * hid / 2, 0, 399);
            bucket[score].push_back(std::int32_t(node.size())); node.push_back({s, parent, m}); ++perStage[b->dealt];
        };
        visit(-1, {});
        std::mt19937 rng(1); std::size_t popped = 0; int at = 0;
        const char* why = "exhausted (heuristically, not a proof)";
        while (events.size() < maxEvents) {
            if (node.size() > limit) { why = "node limit"; break; }
            if ((popped & 1023) == 0 && el() > secs) { why = "time"; break; }
            // mostly best first, every fourth pop from a random bucket for diversity
            at = 0;
            if (popped++ % 4 == 3) { at = int(rng() % 400); while (at < 400 && bucket[at].empty()) ++at; if (at == 400) at = 0; }
            while (at < 400 && bucket[at].empty()) ++at;
            if (at == 400) break;
            const auto i = bucket[at].back(); bucket[at].pop_back();
            b->load(Packed(node[i].s)); Undo u; Move mv[Board<>::kMaxMoves + 1]; int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal();
            const int done = b->done;
            for (int m = 0; m < n; ++m) {
                b->make(mv[m], u); bool ev = b->done > done; for (int c = 0; c < 10; ++c) ev |= !b->len[c];
                if (ev) {
                    ++evSeen; std::uint64_t sig = b->dealt; int hid = 0;  // keep one event per rank picture
                    for (int c = 0; c < 10; ++c) { sig = mix64(sig ^ 99); for (int j = 0; j < b->len[c]; ++j) sig = mix64(sig ^ std::uint64_t(rankOf(b->card[c][j]))); hid += std::max(0, prefix(c) - 1); }
                    if (++evPer[sig] == 1) { Packed s; b->save(s); events.push_back({s, i, mv[m]}); ++evStage[b->dealt]; evRun += b->done > done; leastHidden = std::min(leastHidden, hid); }
                } else visit(i, mv[m]);
                b->unmake(u);
            }
        }
        std::cout << id << " events=" << events.size() << " (" << evSeen << " seen, runs " << evRun << ") by-stage=";
        for (auto x : evStage) std::cout << x << ',';
        std::cout << " states=" << node.size() << " signatures=" << per.size() << " least-hidden=" << leastHidden << (events.size() < maxEvents ? why : "") << " s=" << el() << std::endl;
        std::atomic<std::size_t> next{0}, tried{0}; std::atomic<bool> won{false}; std::mutex mu; std::vector<Move> line; Stats best; best.leastHidden = 99;
        { std::vector<std::jthread> pool;
        for (int k = 0; k < threads; ++k) pool.emplace_back([&] {
            auto q = std::make_unique<Board<>>(); q->init(p.stock, kNoWeights);
            SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = width; Limits lim; lim.seconds = 60; lim.stop = &won;
            for (std::size_t i; !won && (i = next++) < events.size();) {
                q->load(events[i].s);
                const auto r = solve(q->position(), cfg, lim); ++tried;
                std::lock_guard g(mu);
                best.maxEmpty = std::max(best.maxEmpty, r.stats.maxEmpty); best.leastHidden = std::min(best.leastHidden, r.stats.leastHidden); best.bestDone = std::max(best.bestDone, r.stats.bestDone);
                if (r.status == Status::SOLVED && !won) {
                    won = true; line = {events[i].m};
                    for (auto j = events[i].parent; j > 0; j = node[j].parent) line.push_back(node[j].m);
                    std::reverse(line.begin(), line.end()); line.insert(line.end(), r.solution.begin(), r.solution.end());
                }
            }
        }); }
        const bool ok = won && verifySolution(d, movesText(line)).ok;
        std::cout << id << (won ? ok ? " WON" : " INVALID" : " not won") << " beams=" << tried << " max-empty=" << best.maxEmpty << " least-hidden=" << best.leastHidden << " runs=" << best.bestDone << " s=" << el() << std::endl;
        if (ok) std::cout << "LINE " << id << ' ' << movesText(line) << std::endl;
    }
}
