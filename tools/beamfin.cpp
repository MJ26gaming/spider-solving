// beamfin WIDTH THREADS < "id deck": what the constructive finisher would save inside a beam search. One run per deal, so both columns see the same random choices.
// The beam runs as if there were no finisher. Beside it, every position kept after the last stock row is tried until the first success. Output per deal:
// id won expanded_total finished expanded_at_finish finisher_calls finisher_us search_us_total search_us_at_finish   (search times exclude the finisher)
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_set>
#include "spider/deal.hpp"
#include "spider/finish.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/verifier.hpp"
using namespace spider; using Clock = std::chrono::steady_clock;
struct Node { std::int32_t parent; Move m; }; struct Cand { int score; std::int32_t parent; std::uint32_t slot; Move m; }; struct Item { Packed s; std::int32_t id; int score; };
static std::string one(const std::string& id, const std::string& d, int width) {
    static const EvalTables tab = expandWeights(defaultWeights()); const auto p = initialPosition(parseDeck(d));
    auto b = std::make_unique<Board<>>(), c = std::make_unique<Board<>>(); b->init(p.stock, tab); b->load(p); c->init(p.stock, tab); std::mt19937_64 rng(1); Undo u;
    std::vector<Node> node{{-1, {}}}; std::vector<Item> cur, nxt; long expanded = 0, atFin = -1, calls = 0; bool won = false, fin = false; double finNs = 0, searchAtFin = -1; const auto t0 = Clock::now();
    const auto search = [&] { return std::chrono::duration<double, std::micro>(Clock::now() - t0).count() - finNs / 1000; };
    const auto attempt = [&](const Item& x) {
        if (fin) return; const auto t = Clock::now(); c->load(x.s); std::vector<Move> m; Finisher f(*c, m); const bool ok = f.finish(); finNs += std::chrono::duration<double, std::nano>(Clock::now() - t).count(); ++calls;
        if (ok) { fin = true; atFin = expanded; searchAtFin = search(); std::vector<Move> l; for (auto j = x.id; j > 0; j = node[std::size_t(j)].parent) l.push_back(node[std::size_t(j)].m); std::reverse(l.begin(), l.end()); l.insert(l.end(), m.begin(), m.end()); if (!verifySolution(d, movesText(l)).ok) { std::cerr << "INVALID\n"; std::exit(1); } }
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
    return id + ' ' + std::to_string(won) + ' ' + std::to_string(expanded) + ' ' + std::to_string(fin) + ' ' + std::to_string(atFin) + ' ' + std::to_string(calls) + ' ' + std::to_string(long(finNs / 1000)) + ' ' + std::to_string(long(search())) + ' ' + std::to_string(long(searchAtFin)) + '\n';
}
int main(int, char** a) {
    std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d); std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) { const auto r = one(in[i].first, in[i].second, atoi(a[1])); std::lock_guard g(mu); std::cout << r << std::flush; } });
}
