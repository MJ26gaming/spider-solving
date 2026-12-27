// Quality-diversity search (MAP-Elites with several emitters). qd SECONDS THREADS [PARTS=31] [SEED=1] [WIDTH=64] [DUMP] [COUNT=2000] < "id deck". Each deal gets one thread for SECONDS.
// Archive: cells keyed by a description of the position (see describe), each keeping its K best positions by the ordinary evaluation. A position that scores badly survives if nothing better fills its cell.
// Loop: choose a stock stage, then a cell that was seldom used, then one of its elites; run an emitter from it to the end of the game; offer every survivor of every level to the archive.
// Emitter: a narrow beam with its own objective. PARTS switches the ideas on one by one, for ablation:
//   1  niches: half of each level and of each stock pool goes to the best of every niche instead of the best overall
//   2  objectives: evaluation weights multiplied by random factors, 24 fixed variants, chosen by a bandit on the number of cells they open
//   4  novelty: every second emitter refuses positions that any earlier emitter has kept
//   8  rich description (all dimensions); without it only stage, runs, empty columns and hidden cards
//  16  pruning: a chosen elite that the support rule with the order rule proves lost (at most 400 abstract states) is removed and another is chosen
// DUMP: file for up to COUNT elites per deal still open, as starting lines for gpubeam: cells in random order, one elite each, those condemned by the support rule left out.
// Heuristic only; never a proof. A win is replayed by the verifier before it is printed.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <climits>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/support.hpp"
#include "spider/verifier.hpp"
using namespace spider;
using Clock = std::chrono::steady_clock;
struct Node { std::int32_t parent; Move m; };
struct Elite { Packed s; std::int32_t node; int score; std::uint8_t hadEmpty; };
struct Cell { std::vector<Elite> v; int picks = 0; bool known = false; };
struct Coarse { std::vector<std::uint64_t> fine; int picks = 0; };
static std::vector<EvalTables> objectives(int n) {
    std::vector<EvalTables> t; t.push_back(expandWeights(defaultWeights())); std::mt19937 g(12345); std::normal_distribution<double> z(0, 0.7);
    // groups of features that are scaled together: order in columns, hidden cards, empty columns, finished runs, mobility, kings
    const int group[NF] = {0, 0, 0, 0, 0, 0, 0, 0, 5, 5, 1, 1, 1, 1, 1, 2, 2, 2, 2, 3, 4, 4, 4, 5};
    while (int(t.size()) < n) { Weights w = defaultWeights(); double f[6]; for (auto& x : f) x = std::exp(z(g)); f[3] = std::min(f[3], 1.5); for (auto& a : w) for (int i = 0; i < NF; ++i) a[std::size_t(i)] = int(std::lround(a[std::size_t(i)] * f[group[i]])); t.push_back(expandWeights(w)); }
    return t;
}
struct Desc { std::uint32_t coarse; std::uint64_t fine; std::uint32_t niche; };
static Desc describe(const Board<>& b, int hadEmpty, bool rich) {
    int hid = 0, empty = 0, seg = 0, kings = 0, hi = 0, lo = 99, suits[4] = {}; std::uint32_t tops = 0, bases = 0;
    for (int c = 0; c < 10; ++c) {
        const int n = b.len[c]; hid += b.hidden[c]; empty += !n; hi = std::max(hi, n); lo = std::min(lo, n); if (!n) continue;
        const Card t = b.card[c][n - 1]; tops |= 1u << rankOf(t); ++suits[suitOf(t)]; bases |= 1u << (rankOf(t) + b.run[c][n - 1] - 1);
        seg += b.breaks[c][n - 1] + 1; for (int i = 1; i < n; ++i) kings += rankOf(b.card[c][i]) == 13;
    }
    const int moves = std::popcount(bases << 1 & tops), open = std::popcount(tops); int nsuit = 0; for (int s : suits) nsuit += s > 0;
    Desc d; d.coarse = std::uint32_t(b.dealt << 16 | (hid / 2) << 8 | std::min(empty, 7) << 4 | b.done);
    d.niche = std::uint32_t((hid / 2) << 12 | std::min(empty, 3) << 10 | std::min(seg / 3, 15) << 6 | b.done << 2 | std::min(moves, 3)); if (!rich) d.niche = d.coarse;
    d.fine = d.coarse; if (rich) d.fine = std::uint64_t(d.coarse) << 32 | unsigned(std::min(seg / 3, 15)) << 24 | unsigned(std::min(kings / 2, 3)) << 20 | unsigned(open / 2) << 16 | unsigned(std::min((hi - lo) / 4, 3)) << 12 | unsigned(std::min(moves, 5)) << 8 | unsigned(std::min(hadEmpty, 3)) << 4 | unsigned(nsuit);
    return d;
}
struct Cand { int score; std::int32_t slot; Move m; std::uint64_t h; std::uint32_t niche; };
struct Item { Packed s; std::int32_t node; std::uint8_t hadEmpty; };
struct Pool { int score; Item x; std::uint32_t niche; };
// Best W of v; with niches: W/2 best, then the best of each niche in turn.
template <class V> static void choose(V& v, std::size_t W, bool niches) {
    if (v.size() <= W) return;
    const auto better = [](const auto& a, const auto& b) { return a.score > b.score; };
    if (!niches) { std::nth_element(v.begin(), v.begin() + std::ptrdiff_t(W), v.end(), better); v.resize(W); return; }
    std::sort(v.begin(), v.end(), better); V out(v.begin(), v.begin() + std::ptrdiff_t(W / 2)); std::unordered_map<std::uint32_t, int> used; for (auto& x : out) ++used[x.niche];
    std::vector<std::pair<int, std::size_t>> rest; for (std::size_t i = W / 2; i < v.size(); ++i) rest.push_back({used[v[i].niche]++, i});
    std::sort(rest.begin(), rest.end()); for (std::size_t i = 0; out.size() < W; ++i) out.push_back(v[rest[i].second]); v.swap(out);
}
static std::string search(const std::string& id, const std::string& deck, double secs, int parts, std::uint64_t seed, int baseWidth, const char* dump, std::size_t count) {
    static const auto tables = objectives(24); constexpr std::size_t K = 3; const bool rich = parts & 8;
    const auto t0 = Clock::now(); const auto el = [&] { return std::chrono::duration<double>(Clock::now() - t0).count(); };
    const auto p = initialPosition(parseDeck(deck)); auto b = std::make_unique<Board<>>(), q = std::make_unique<Board<>>(); b->init(p.stock, tables[0]); q->init(p.stock, tables[0]); b->load(p);
    std::mt19937_64 rng(seed); std::vector<Node> node{{-1, {}}}; std::unordered_map<std::uint64_t, Cell> cell; std::unordered_map<std::uint32_t, Coarse> coarse; std::vector<std::uint32_t> byStage[6];
    std::vector<std::uint64_t> kept(1u << 21); const auto keptAt = [&](std::uint64_t h) -> std::uint64_t& { return kept[h & (kept.size() - 1)]; };
    long dead = 0, inRow = 0, opened = 0, improved = 0, emissions = 0, expanded = 0; std::vector<Move> line; std::int32_t atE[11] = {}, atR[9] = {}; int leastHidden = 99;
    const auto offer = [&](const Item& x) {
        q->load(x.s); const int sc = q->score(); const Desc d = describe(*q, x.hadEmpty, rich); int e = 0, hid = q->hiddenTotal(); for (int c = 0; c < 10; ++c) e += !q->len[c];
        if (e && !atE[e]) atE[e] = x.node; if (q->done && !atR[q->done]) atR[q->done] = x.node; leastHidden = std::min(leastHidden, hid);
        auto& c = cell[d.fine]; if (!c.known) { c.known = true; auto& k = coarse[d.coarse]; if (k.fine.empty()) byStage[q->dealt].push_back(d.coarse); k.fine.push_back(d.fine); ++opened; }
        for (auto& o : c.v) if (o.s == x.s) return;
        if (c.v.size() < K) c.v.push_back({x.s, x.node, sc, x.hadEmpty}); else { auto w = std::min_element(c.v.begin(), c.v.end(), [](auto& a, auto& b) { return a.score < b.score; }); if (w->score >= sc) return; *w = {x.s, x.node, sc, x.hadEmpty}; }
        ++improved; };
    { Item r{{}, 0, 0}; b->save(r.s); offer(r); }
    double gain[24], used[24]; std::fill(gain, gain + 24, 1.0); std::fill(used, used + 24, 1.0);
    Move mv[Board<>::kMaxMoves + 1]; std::vector<Item> cur, nxt; std::vector<Cand> cand; std::vector<Pool> pool; std::unordered_set<std::uint64_t> seen;
    while (el() < secs && line.empty() && node.size() < 150000000) {
        // where from: a random stage that has cells, the least used of a few coarse cells, the least used of a few of its fine cells, a random elite
        int st; do st = int(rng() % 6); while (byStage[st].empty());
        std::uint32_t ck = 0; int bp = INT_MAX; for (int t = 0; t < 4; ++t) { const auto k = byStage[st][rng() % byStage[st].size()]; if (coarse[k].picks < bp) bp = coarse[k].picks, ck = k; }
        auto& C = coarse[ck]; ++C.picks; Cell* from = nullptr; for (int t = 0; t < 4; ++t) { auto& c = cell[C.fine[rng() % C.fine.size()]]; if (!from || c.picks < from->picks) from = &c; } ++from->picks;
        if (from->v.empty()) continue;
        const std::size_t which = rng() % from->v.size(); const Elite start = from->v[which];
        if (parts & 16) { q->load(start.s); const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) col[c] = q->card[c], len[c] = q->len[c];
            if (supportProof<10, 13>(col, len, p.stock.data() + 10 * q->dealt, q->dealsLeft(), 400, q->hidden).lost) { from->v[which] = from->v.back(); from->v.pop_back(); ++dead; if (++inRow < 2000) continue; } inRow = 0; }
        int obj = 0; if (parts & 2) { double top = -1; for (int k = 0; k < 24; ++k) { const double s = gain[k] / used[k] * (0.5 + double(rng() % 1000) / 1000); if (s > top) top = s, obj = k; } }
        const bool novel = (parts & 4) && (emissions & 1); const std::size_t W = std::size_t(baseWidth) << (rng() % 3); const int noise = 40; const std::uint64_t salt = rng(); const long before = opened; ++emissions;
        b->init(p.stock, tables[std::size_t(obj)]); cur.assign(1, {start.s, start.node, start.hadEmpty});
        for (int stage = start.s.dealt; !cur.empty() && line.empty(); ++stage) {
            const bool last = stage >= 5; seen.clear(); pool.clear(); int best = INT_MIN, stale = 0;
            for (int depth = 0; depth < (last ? 260 : 90) && !cur.empty() && stale < (last ? 30 : 8) && line.empty(); ++depth) {
                ++stale; cand.clear();
                for (std::size_t i = 0; i < cur.size() && line.empty(); ++i) {
                    b->load(cur[i].s); if (!depth) seen.insert(b->hash()); ++expanded; const int n = b->moves(mv, false); Board<>::Cached k; b->cache(k); Undo u;
                    for (int j = 0; j < n; ++j) {
                        int s; std::uint64_t h;
                        if (b->completes(mv[j])) { b->make(mv[j], u); s = b->score(); h = b->hash(); const bool win = b->done == 8; b->unmake(u); if (win) { line.push_back(mv[j]); for (auto a = cur[i].node; a > 0; a = node[std::size_t(a)].parent) line.push_back(node[std::size_t(a)].m); std::reverse(line.begin(), line.end()); break; } }
                        else b->child(k, mv[j], s, h);
                        if (!seen.insert(h).second || (novel && keptAt(h) == h)) continue;
                        cand.push_back({s + int(mix64(h ^ salt) % noise), std::int32_t(i), mv[j], h, 0});
                    }
                    if (b->canDeal()) { b->make(Move::deal(), u); const int s = b->score() + int(mix64(b->hash() ^ salt) % noise); if (!novel || keptAt(b->hash()) != b->hash()) { pool.push_back({s, {{}, cur[i].node, cur[i].hadEmpty}, describe(*b, cur[i].hadEmpty, rich).niche}); b->save(pool.back().x.s); if (s > best) best = s, stale = 0; if (pool.size() > 8 * W) choose(pool, 2 * W, parts & 1); } }
                }
                if (!line.empty()) break;
                if (parts & 1) { choose(cand, 5 * W, false); if (cand.size() > W) { for (auto& c : cand) { b->load(cur[std::size_t(c.slot)].s); Undo u; b->make(c.m, u); c.niche = describe(*b, 0, rich).niche; } } }
                choose(cand, W, parts & 1); nxt.clear();
                for (auto& c : cand) {
                    const auto& from2 = cur[std::size_t(c.slot)]; b->load(from2.s); Undo u; b->make(c.m, u); int e = 0; for (int x = 0; x < 10; ++x) e += !b->len[x];
                    node.push_back({from2.node, c.m}); nxt.push_back({{}, std::int32_t(node.size() - 1), std::max(from2.hadEmpty, std::uint8_t(std::min(e, 3)))}); b->save(nxt.back().s); keptAt(c.h) = c.h; offer(nxt.back());
                    if (last && c.score > best) best = c.score, stale = 0;
                }
                cur.swap(nxt);
            }
            cur.clear(); if (last || !line.empty()) break;
            choose(pool, W, parts & 1); for (auto& x : pool) { node.push_back({x.x.node, Move::deal()}); x.x.node = std::int32_t(node.size() - 1); cur.push_back(x.x); offer(x.x); }
        }
        gain[obj] = 0.98 * gain[obj] + double(opened - before) / double(W); used[obj] = 0.98 * used[obj] + 1;
    }
    const bool won = !line.empty(), ok = won && verifySolution(deck, movesText(line)).ok; std::string out;
    const auto put = [&](char k, int n, std::int32_t at) { if (!at) return; std::vector<Move> l; for (auto j = at; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); out += id + ' ' + k + std::to_string(n) + ' ' + movesText(l) + '\n'; };
    int me = 0, mr = 0; for (int n = 1; n <= 10; ++n) { put('E', n, atE[n]); if (atE[n]) me = n; } for (int n = 1; n <= 8; ++n) { put('R', n, atR[n]); if (atR[n]) mr = n; }
    out += id + (won ? ok ? " WON" : " INVALID" : " open") + " s=" + std::to_string(el()) + " emissions=" + std::to_string(emissions) + " expanded=" + std::to_string(expanded) + " dead=" + std::to_string(dead) + " cells=" + std::to_string(opened) + " coarse=" + std::to_string(coarse.size()) + " nodes=" + std::to_string(node.size()) + " max-empty=" + std::to_string(me) + " max-runs=" + std::to_string(mr) + " least-hidden=" + std::to_string(leastHidden) + '\n';
    if (dump && !won) {
        std::vector<std::uint64_t> ks; for (auto& [k, c] : cell) if (!c.v.empty()) ks.push_back(k);
        std::sort(ks.begin(), ks.end()); std::shuffle(ks.begin(), ks.end(), rng); std::string all; std::size_t n = 0;
        for (auto k : ks) { if (n == count) break; const auto& v = cell[k].v; const Elite& e = v[rng() % v.size()]; if (e.node <= 0) continue; q->load(e.s); const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) col[c] = q->card[c], len[c] = q->len[c];
            if (supportProof<10, 13>(col, len, p.stock.data() + 10 * q->dealt, q->dealsLeft(), 400, q->hidden).lost) continue;
            std::vector<Move> l; for (auto j = e.node; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); std::string t = movesText(l); for (char& c : t) if (c == ' ') c = ','; all += id + "#q" + std::to_string(n++) + ' ' + deck + ' ' + t + '\n'; }
        static std::mutex mu; std::lock_guard g(mu); std::ofstream(dump, std::ios::app) << all;
    }
    if (ok) out += "LINE " + id + ' ' + movesText(line) + '\n';
    return out;
}
int main(int argc, char** a) {
    const double secs = atof(a[1]); const int T = atoi(a[2]), parts = argc > 3 ? atoi(a[3]) : 31, width = argc > 5 ? atoi(a[5]) : 64; const std::uint64_t seed = argc > 4 ? std::uint64_t(atoll(a[4])) : 1;
    std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d);
    std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < T; ++t) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) { const auto r = search(in[i].first, in[i].second, secs, parts, seed, width, argc > 6 ? a[6] : nullptr, argc > 7 ? std::size_t(atoll(a[7])) : 2000); std::lock_guard g(mu); std::cout << r << std::flush; } });
}
