// condpos WIDTH THREADS < "id deck": how many of the positions that a beam search keeps after the last stock row satisfy each sufficient condition. The search itself is not influenced.
// Output per deal: id won expanded positions | positions satisfying: chain theorem, descending theorem, corollary, generalised corollary, greedy program (old), greedy program (new) | generalised but not simple corollary, generalised corollary but not old greedy | expanded at first success of the six
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_set>
#include "spider/deal.hpp"
#include "spider/descend.hpp"
#include "spider/finish.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/verifier.hpp"
using namespace spider; using Clock = std::chrono::steady_clock;
struct Node { std::int32_t parent; Move m; }; struct Cand { int score; std::int32_t parent; std::uint32_t slot; Move m; }; struct Item { Packed s; std::int32_t id; int score; };
static std::string one(const std::string& id, const std::string& d, int width) {
    static const EvalTables tab = expandWeights(defaultWeights()); const auto p = initialPosition(parseDeck(d));
    auto b = std::make_unique<Board<>>(), c = std::make_unique<Board<>>(); b->init(p.stock, tab); b->load(p); c->init(p.stock, tab); std::mt19937_64 rng(1); Undo u;
    std::vector<Node> node{{-1, {}}}; std::vector<Item> cur, nxt; long expanded = 0; bool won = false;
    std::array<long, 8> n{}; std::array<long, 6> first; first.fill(-1); long total = 0;
    const auto attempt = [&](const Item& x) {
        ++total; bool h[6]; std::vector<Move> m;
        for (int w = 0; w < 6; ++w) { c->load(x.s); m.clear(); Finisher f(*c, m); Descend<> g(*c, m); h[w] = w == 0 ? f.ready() : w == 1 ? g.ready() : w == 2 ? g.settle() : w == 3 ? g.settleGaps() : w == 4 ? f.finish() : g.finish(); n[std::size_t(w)] += h[w]; if (h[w] && first[std::size_t(w)] < 0) first[std::size_t(w)] = expanded; }
        n[6] += h[3] && !h[2]; n[7] += h[3] && !h[4];
        if (h[2] && !h[3]) std::cerr << "simple corollary holds, generalised one does not\n";
    };
    { Packed s; b->save(s); cur.push_back({s, 0, 0}); } Move mv[Board<>::kMaxMoves + 1];
    for (int stage = 0; stage <= 5 && !won; ++stage) {
        std::unordered_set<std::uint64_t> seen; std::vector<Item> dealt; int best = -1 << 30, stale = 0;
        if (stage == 5) for (auto& x : cur) attempt(x);
        while (!cur.empty() && stale < 14 && !won) {
            std::vector<Cand> cand;
            for (std::uint32_t i = 0; i < cur.size(); ++i) {
                b->load(cur[i].s); ++expanded;
                if (stage < 5 && b->canDeal()) { b->make(Move::deal(), u); Packed s; b->save(s); node.push_back({cur[i].id, Move::deal()}); dealt.push_back({s, std::int32_t(node.size() - 1), b->score() + int(rng() % 64)}); b->unmake(u); }
                const int n = b->moves(mv, false); for (int m = 0; m < n; ++m) { b->make(mv[m], u); if (seen.insert(b->hash()).second) cand.push_back({b->score() + int(rng() % 64), cur[i].id, i, mv[m]}); b->unmake(u); }
            }
            const auto cut = [&](auto& v) { if (v.size() > std::size_t(width)) { std::nth_element(v.begin(), v.begin() + width, v.end(), [](auto& x, auto& y) { return x.score > y.score; }); v.resize(std::size_t(width)); } };
            if (dealt.size() > std::size_t(4 * width)) cut(dealt); cut(cand); nxt.clear(); int top = -1 << 30;
            for (auto& q : cand) { b->load(cur[q.slot].s); b->make(q.m, u); won |= b->done == 8; Packed s; b->save(s); node.push_back({q.parent, q.m}); nxt.push_back({s, std::int32_t(node.size() - 1), q.score}); top = std::max(top, q.score); }
            if (stage == 5) for (auto& x : nxt) attempt(x);
            if (top > best) best = top, stale = 0; else ++stale;
            cur.swap(nxt);
        }
        std::sort(dealt.begin(), dealt.end(), [](auto& x, auto& y) { return x.score > y.score; }); if (dealt.size() > std::size_t(width)) dealt.resize(std::size_t(width)); cur = std::move(dealt);
    }
    std::string r = id + ' ' + std::to_string(won) + ' ' + std::to_string(expanded) + ' ' + std::to_string(total); for (auto v : n) r += ' ' + std::to_string(v); for (auto v : first) r += ' ' + std::to_string(v); return r + '\n';
}
int main(int, char** a) {
    std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d); std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) { const auto r = one(in[i].first, in[i].second, atoi(a[1])); std::lock_guard g(mu); std::cout << r << std::flush; } });
}
