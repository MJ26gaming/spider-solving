// deeplines WIDTH KEEP THREADS < "id deck": deepest lines of play of a beam, whether or not anything was achieved. The milestone tools store a line only when a column is emptied or a run completed; this one is for deals where that never happened.
// Stage by stage like the solver: the best WIDTH positions met in a stage take the next stock row. Heuristic: hash comparison, cuts. Its lines are legal play, nothing else is claimed.
// Output "id label deck moves", as tools/backtrack reads it. Labels: E first emptied column, R first completed run, L one of the KEEP final positions with the fewest face-down cards; stderr: summary.
#include <algorithm>
#include <atomic>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
using namespace spider;
using B = Board<>;
struct Node { std::int32_t up; Move m; };
struct At { int score; std::int32_t node; Packed p; };
int main(int, char** a) {
    const std::size_t W = std::size_t(atoll(a[1])), keep = std::size_t(atoll(a[2])); std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d);
    const EvalTables w = expandWeights(defaultWeights()); std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < atoi(a[3]); ++t) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) {
        const auto& [id, deck] = in[i]; const auto p0 = initialPosition(parseDeck(deck)); auto b = std::make_unique<B>(); b->init(p0.stock, w); b->load(p0); std::vector<Node> node{{-1, Move::deal()}}; Packed k; b->save(k); std::vector<At> now{{b->score(), 0, k}}, stage, cand; Undo u; Move mv[B::kMaxMoves + 1]; int e = -1, r = -1, hidden = 99;
        const auto path = [&](std::int32_t n) { std::vector<Move> v; for (; n > 0; n = node[std::size_t(n)].up) v.push_back(node[std::size_t(n)].m); std::reverse(v.begin(), v.end()); return movesText(v); };
        const auto better = [](const At& x, const At& y) { return x.score != y.score ? x.score > y.score : x.node < y.node; };
        for (int row = 0; row <= 5; ++row) { std::unordered_set<std::uint64_t> seen; stage = now; for (auto& x : now) { b->load(x.p); seen.insert(b->hash()); }
            for (int level = 0; level < 120 && !now.empty(); ++level) { cand.clear();
                for (auto& x : now) { b->load(x.p); const int n = b->moves(mv, false); for (int j = 0; j < n; ++j) { b->make(mv[j], u); if (seen.insert(b->hash()).second) { node.push_back({x.node, mv[j]}); const auto me = std::int32_t(node.size()) - 1; b->save(k); cand.push_back({b->score(), me, k}); int empty = 0, h = 0; for (int c = 0; c < 10; ++c) empty += !b->len[c], h += b->hidden[c]; hidden = std::min(hidden, h); if (empty && e < 0) e = me; if (b->done && r < 0) r = me; } b->unmake(u); } }
                if (cand.size() > W) { std::nth_element(cand.begin(), cand.begin() + std::ptrdiff_t(W), cand.end(), better); cand.resize(W); }
                now = cand; stage.insert(stage.end(), cand.begin(), cand.end()); if (stage.size() > 2 * W) { std::nth_element(stage.begin(), stage.begin() + std::ptrdiff_t(W), stage.end(), better); stage.resize(W); } }
            if (row == 5) break; if (stage.size() > W) { std::nth_element(stage.begin(), stage.begin() + std::ptrdiff_t(W), stage.end(), better); stage.resize(W); }
            now.clear(); for (auto& x : stage) { b->load(x.p); if (!b->canDeal()) continue; b->make(Move::deal(), u); node.push_back({x.node, Move::deal()}); b->save(k); now.push_back({b->score(), std::int32_t(node.size()) - 1, k}); } }
        const auto down = [](const At& x) { int h = 0; for (int c = 0; c < 10; ++c) h += x.p.hidden[c]; return h; }; std::sort(stage.begin(), stage.end(), [&](auto& x, auto& y) { const int p = down(x), q = down(y); return p != q ? p < q : better(x, y); });
        std::ostringstream o; if (e >= 0) o << id << " E1 " << deck << ' ' << path(e) << '\n'; if (r >= 0) o << id << " R1 " << deck << ' ' << path(r) << '\n'; for (std::size_t j = 0, step = std::max<std::size_t>(1, stage.size() / 50 / keep), n = 0; j < stage.size() && n < keep; j += step, ++n) o << id << " L " << deck << ' ' << path(stage[j].node) << '\n';
        std::lock_guard g(mu); std::cout << o.str() << std::flush; std::cerr << id << " event " << (e >= 0 ? "column " : "") << (r >= 0 ? "run " : "") << (e < 0 && r < 0 ? "none " : "") << "least-face-down " << hidden << " nodes " << node.size() << '\n'; } });
}
