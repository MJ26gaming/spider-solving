// miles WIDTH SEED THREADS GOALS [LASTSTAGE=5] < "id deck [moves,played,first]": beams aimed at milestones. GOALS is any of e (empty columns) r (runs) x (uncover) w (win), one beam each.
// For every milestone met by any beam the shortest line found is printed: "id MILESTONE line". Milestones: E1..E4 empty columns at once, R1..R7 runs completed,
// X no face-down card, XS the same with the stock used up, W win. Not finding one proves nothing.
#include <algorithm>
#include <atomic>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <thread>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
using namespace spider;
struct Node { std::int32_t parent; Move m; };
struct Cand { int score; std::uint64_t h; std::int32_t parent; std::uint32_t slot; Move m; };
using Lines = std::map<std::string, std::vector<Move>>;
static std::array<std::atomic<int>, 100000> gHidden;  // fewest face-down cards seen, per input line (reported on the "done" line)
static void beam(const Position& p, const std::vector<Move>& pre, char goal, int width, std::uint64_t seed, int last, Lines& out, std::atomic<int>& fewest) {
    static const EvalTables tab = expandWeights(defaultWeights());
    auto b = std::make_unique<Board<>>(); b->init(p.stock, tab); b->load(p); std::mt19937_64 rng(seed); Undo u; for (Move m : pre) b->make(m, u);
    std::vector<Node> node{{-1, {}}}; struct Item { Packed s; std::int32_t id; int score; };
    std::vector<Item> cur, nxt; std::map<std::string, std::int32_t> hit;
    const auto extra = [&](const Board<>& q) {
        int e = 0, run = 0, low = 99, hid = q.hiddenTotal();
        for (int c = 0; c < 10; ++c) { e += !q.len[c]; if (q.len[c]) { run = std::max(run, int(q.run[c][q.len[c] - 1])); int seg = 5 * q.hidden[c]; for (int i = q.hidden[c]; i < q.len[c]; ++i) seg += 3 * (i == q.hidden[c] || rankOf(q.card[c][i - 1]) != rankOf(q.card[c][i]) + 1); if (!(q.len[c] == 1 && rankOf(q.card[c][0]) == 13)) low = std::min(low, seg); } }
        switch (goal) { case 'e': return 900 * e - 60 * low; case 'r': return 40 * run * run + 4000 * q.done; case 'x': return -400 * hid; default: return 0; }
    };
    const auto note = [&](const Board<>& q, std::int32_t id) {
        int e = 0; for (int c = 0; c < 10; ++c) e += !q.len[c];
        const auto put = [&](const std::string& k) { hit.emplace(k, id); };
        if (q.done == 8) { put("W"); return; }
        for (int k = 1; k <= std::min(e, 4); ++k) put("E" + std::to_string(k));
        for (int k = 1; k <= q.done; ++k) put("R" + std::to_string(k));
        { const int v = q.hiddenTotal(); int o = fewest; while (o > v && !fewest.compare_exchange_weak(o, v)); }
        if (!q.hiddenTotal()) { put("X"); if (!q.dealsLeft()) put("XS"); }
    };
    { Packed s; b->save(s); cur.push_back({s, 0, 0}); }
    Move mv[Board<>::kMaxMoves + 1];
    for (int stage = b->dealt; stage <= last && !hit.count("W"); ++stage) {
        std::unordered_set<std::uint64_t> seen; std::vector<Item> dealt; int best = -1 << 30, stale = 0;
        while (!cur.empty() && stale < 14 && !hit.count("W")) {
            std::vector<Cand> cand;
            for (std::uint32_t i = 0; i < cur.size(); ++i) {
                b->load(cur[i].s);
                if (stage < last && b->canDeal()) { b->make(Move::deal(), u); Packed s; b->save(s); const int v = b->score() + extra(*b) + int(rng() % 64); node.push_back({cur[i].id, Move::deal()}); note(*b, std::int32_t(node.size() - 1)); dealt.push_back({s, std::int32_t(node.size() - 1), v}); b->unmake(u); }
                const int n = b->moves(mv, false);
                for (int m = 0; m < n; ++m) { b->make(mv[m], u); const auto h = b->hash(); if (seen.insert(h).second) cand.push_back({b->score() + extra(*b) + int(rng() % 64), h, cur[i].id, i, mv[m]}); b->unmake(u); }
            }
            if (dealt.size() > std::size_t(4 * width)) { std::nth_element(dealt.begin(), dealt.begin() + width, dealt.end(), [](auto& x, auto& y) { return x.score > y.score; }); dealt.resize(std::size_t(width)); }
            if (cand.size() > std::size_t(width)) { std::nth_element(cand.begin(), cand.begin() + width, cand.end(), [](auto& x, auto& y) { return x.score > y.score; }); cand.resize(std::size_t(width)); }
            nxt.clear(); int top = -1 << 30;
            for (auto& c : cand) { b->load(cur[c.slot].s); b->make(c.m, u); Packed s; b->save(s); node.push_back({c.parent, c.m}); nxt.push_back({s, std::int32_t(node.size() - 1), c.score}); note(*b, nxt.back().id); top = std::max(top, c.score); }
            if (top > best) best = top, stale = 0; else ++stale;
            cur.swap(nxt);
        }
        std::sort(dealt.begin(), dealt.end(), [](auto& x, auto& y) { return x.score > y.score; }); if (dealt.size() > std::size_t(width)) dealt.resize(std::size_t(width));
        cur = std::move(dealt);
    }
    for (auto& [k, id] : hit) { std::vector<Move> l; for (auto j = id; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); l.insert(l.begin(), pre.begin(), pre.end()); auto it = out.find(k); if (it == out.end() || it->second.size() > l.size()) out[k] = l; }
}
int main(int argc, char** a) {
    const int width = atoi(a[1]), T = atoi(a[3]), last = argc > 5 ? atoi(a[5]) : 5; const std::uint64_t seed = std::uint64_t(atoll(a[2])); const std::string goals = a[4];
    std::vector<std::pair<std::string, std::string>> in; std::vector<std::vector<Move>> pre;
    for (std::string l; std::getline(std::cin, l);) { std::istringstream z(l); std::string i, d, m; z >> i >> d >> m; if (d.empty()) continue; std::replace(m.begin(), m.end(), ',', ' '); in.emplace_back(i, d); pre.push_back(parseMoves(m)); }
    std::vector<Lines> out(in.size()); std::vector<std::mutex> lock(in.size()); std::atomic<std::size_t> next{0}, left{in.size() * goals.size()}; std::vector<std::atomic<int>> togo(in.size()); for (auto& x : togo) x = int(goals.size()); std::mutex io;
    for (auto& x : gHidden) x = 44;
    std::vector<std::jthread> pool;
    for (int k = 0; k < T; ++k) pool.emplace_back([&] {
        for (std::size_t j; (j = next++) < in.size() * goals.size();) {
            const auto i = j / goals.size(); Lines mine; beam(initialPosition(parseDeck(in[i].second)), pre[i], goals[j % goals.size()], width, seed * 7919 + j, last, mine, gHidden[i % 100000]);
            { std::lock_guard g(lock[i]); for (auto& [m, l] : mine) if (!out[i].count(m) || out[i][m].size() > l.size()) out[i][m] = l; }
            if (--togo[i] == 0) { std::lock_guard g(io); for (auto& [m, l] : out[i]) std::cout << in[i].first << ' ' << m << ' ' << movesText(l) << '\n'; std::cout << in[i].first << " done " << gHidden[i % 100000] << std::endl; }
        }
    });
}
