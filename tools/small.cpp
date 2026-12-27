// Reduced Spider games decided completely: which milestones does a deal reach, and is it winnable?
//   small all THREADS                      every ordering of the cards for tiny shapes
//   small random SECONDS THREADS SEED [LIMIT]  random deals of larger shapes, games over LIMIT positions are left out and counted
// Rules as in the full game (no stock row onto an empty column, any unit may go to an empty column, a finished run leaves by itself).
// Milestones of the initial deal (some line reaches it): E1 E2 E3 empty columns at once, R1 R2 runs completed, X no face-down card, XS that with the stock used up, S stock used up.
// Also checked in every position: the structural, capacity and support rules never condemn one from which the game can be won.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>
#include <numeric>
#include <random>
#include <thread>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
#include "spider/support.hpp"
#include "spider/support_memo.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
enum { E1, E2, E3, R1, R2, X, XS, S, NM };
static const char* const kName[NM] = {"E1", "E2", "E3", "R1", "R2", "X", "XS", "S"};
struct Tally { std::uint64_t games = 0, large = 0, won = 0, reach[NM] = {}, lost[NM] = {}, positions = 0, dead = 0, bySupport = 0, supportBeyond = 0, wrong = 0, orderBeyond = 0, noEvent = 0; std::string example[NM]; };
struct PHash { std::size_t operator()(const Packed& p) const { std::uint64_t w[16], h = 0; std::memcpy(w, &p, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; return h; } };

template <int NC, int NR>
void game(const std::vector<Card>& d, int runs, int per, std::size_t limit, Tally& t, bool rules) {
    Position p; p.columns.resize(NC); p.hidden.assign(NC, per - 1);
    for (int i = 0; i < NC * per; ++i) p.columns[i % NC].push_back(d[i]);
    p.stock.assign(d.begin() + NC * per, d.end());
    thread_local auto b = std::make_unique<Board<NC, NR>>(); thread_local auto mv = std::make_unique<Move[]>(Board<NC, NR>::kMaxMoves + 1);
    b->init(p.stock, kNoWeights); b->load(p);
    std::unordered_map<Packed, std::uint32_t, PHash> index; std::vector<Packed> st; std::vector<std::pair<std::uint32_t, std::uint32_t>> edge; std::vector<char> win; std::uint32_t mask = 0;
    const auto add = [&] {
        Packed s; b->saveCanonical(s); auto [it, fresh] = index.emplace(s, std::uint32_t(st.size()));
        if (fresh) {
            st.push_back(s); win.push_back(b->done == runs); int e = 0; for (int c = 0; c < NC; ++c) e += !b->len[c];
            const bool x = !b->hiddenTotal(), g = !b->dealsLeft();
            mask |= (e > 0) << E1 | (e > 1) << E2 | (e > 2) << E3 | (b->done > 0) << R1 | (b->done > 1) << R2 | x << X | (x && g) << XS | g << S;
        }
        return it->second;
    };
    ++t.games; add();
    for (std::uint32_t i = 0; i < st.size(); ++i) {
        if (st.size() > limit) { ++t.large; return; }
        b->load(Packed(st[i])); int n = b->moves(mv.get(), true); if (b->canDeal()) mv[n++] = Move::deal();
        for (int j = 0; j < n; ++j) { Undo u; b->make(mv[j], u); const auto k = add(); b->unmake(u); edge.emplace_back(k, i); }
    }
    std::vector<std::uint32_t> head(st.size() + 1), from(edge.size()), todo;
    for (auto& e : edge) ++head[e.first + 1];
    for (std::size_t i = 0; i < st.size(); ++i) head[i + 1] += head[i];
    { auto at = head; for (auto& e : edge) from[at[e.first]++] = e.second; }
    for (std::uint32_t i = 0; i < st.size(); ++i) if (win[i]) todo.push_back(i);
    while (!todo.empty()) { auto i = todo.back(); todo.pop_back(); for (auto k = head[i]; k < head[i + 1]; ++k) if (!win[from[k]]) { win[from[k]] = 1; todo.push_back(from[k]); } }
    t.won += win[0];
    for (int m = 0; m < NM; ++m) if (mask >> m & 1) { ++t.reach[m]; if (!win[0] && t.lost[m]++ == 0) t.example[m] = p.text(); }
    if (!rules) return;
    SupportMemo<NC, NR> memo(1u << 20); int kings[4] = {}; for (Card x : d) kings[suitOf(x)] += rankOf(x) == NR;
    std::vector<char> ahead(st.size());  // an emptied column or completed run lies ahead (or is there)
    for (std::uint32_t i = 0; i < st.size(); ++i) { bool e = st[i].done; for (int c = 0; c < NC; ++c) e |= !st[i].len[c]; if (e) ahead[i] = 1, todo.push_back(i); }
    while (!todo.empty()) { auto i = todo.back(); todo.pop_back(); for (auto k = head[i]; k < head[i + 1]; ++k) if (!ahead[from[k]]) { ahead[from[k]] = 1; todo.push_back(from[k]); } }
    for (std::uint32_t i = 0; i < st.size(); ++i) {
        b->load(st[i]); const Card* col[NC]; int len[NC]; for (int c = 0; c < NC; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
        const Card* stk = p.stock.data() + b->dealt * NC;
        const bool x = provablyStuck<NC, NR>(col, len, stk, b->dealsLeft()), y = supportProof<NC, NR>(col, len, stk, b->dealsLeft(), 100000).lost;
        const auto o = supportProof<NC, NR>(col, len, stk, b->dealsLeft(), 100000, b->hidden); const bool z = o.lost, quiet = z && !o.event; const Fate mf = memo(*b, 1L << 40, kings); t.orderBeyond += z && !y; t.noEvent += quiet;  // with the order rule
        bool full = !b->done; for (int c = 0; c < NC; ++c) full &= len[c] > 0;
        if (((z && win[i]) || (y && !z) || (z && mf != Fate::LOST) || (mf == Fate::LOST && win[i]) || (quiet && full && ahead[i])) && t.wrong++ == 0) std::printf("ORDER RULE WRONG lost=%d win=%d quiet=%d memo=%d %s\n", z, win[i], quiet, int(mf), b->position().text().c_str());
        ++t.positions; t.dead += !win[i]; t.bySupport += y; t.supportBeyond += y && !x;
        if ((x || y) && win[i] && t.wrong++ == 0) std::printf("COUNTEREXAMPLE structural=%d support=%d %s\n", x, y, b->position().text().c_str());
    }
}
using Fn = void (*)(const std::vector<Card>&, int, int, std::size_t, Tally&, bool);
struct Shape { int nc, nr, runs, suits, per; Fn fn; };
template <int NC, int NR> constexpr Shape sh(int runs, int suits, int per) { return {NC, NR, runs, suits, per, game<NC, NR>}; }
static std::vector<Card> pack(const Shape& s) { std::vector<Card> d; for (int r = 0; r < s.runs; ++r) for (int k = 1; k <= s.nr; ++k) d.push_back(makeCard(r % s.suits, k)); return d; }
static void merge(Tally& a, const Tally& b) {
    a.games += b.games; a.large += b.large; a.won += b.won; a.positions += b.positions; a.dead += b.dead; a.bySupport += b.bySupport; a.supportBeyond += b.supportBeyond; a.wrong += b.wrong; a.orderBeyond += b.orderBeyond; a.noEvent += b.noEvent;
    for (int m = 0; m < NM; ++m) { a.reach[m] += b.reach[m]; if (!a.lost[m]) a.example[m] = b.example[m]; a.lost[m] += b.lost[m]; }
}
int main(int argc, char** a) {
    const std::string mode = argc > 1 ? a[1] : "";
    std::vector<Shape> shapes; double secs = 1e9; int T; std::size_t limit = 2000000; std::uint64_t seed = 1;
    if (mode == "all") { T = atoi(a[2]); shapes = {sh<2, 4>(2, 2, 2), sh<2, 4>(2, 2, 3), sh<2, 5>(2, 2, 3), sh<2, 5>(2, 2, 5), sh<3, 3>(3, 3, 2), sh<3, 3>(3, 3, 3), sh<3, 3>(3, 2, 2)}; }
    else if (mode == "random") {
        secs = atof(a[2]); T = atoi(a[3]); seed = std::uint64_t(atoll(a[4])); limit = argc > 5 ? std::size_t(atoll(a[5])) : 60000;
        shapes = {sh<3, 4>(3, 3, 3), sh<3, 4>(3, 3, 2), sh<3, 3>(4, 2, 2), sh<3, 5>(3, 3, 3), sh<3, 5>(3, 3, 5), sh<4, 4>(3, 3, 2), sh<4, 4>(4, 4, 3), sh<4, 5>(4, 4, 3), sh<4, 5>(4, 4, 4), sh<4, 6>(4, 4, 5), sh<5, 5>(4, 4, 3), sh<5, 4>(5, 4, 3), sh<5, 5>(5, 4, 4), sh<4, 4>(5, 4, 4)};
    } else return 2;
    std::vector<Tally> sum(shapes.size()); std::mutex mu; std::vector<std::jthread> pool; const auto t0 = std::chrono::steady_clock::now();
    if (mode == "all") {
        for (std::size_t j = 0; j < shapes.size(); ++j) {  // work split by the first two cards
            const auto base = pack(shapes[j]); const int n = int(base.size()); std::atomic<int> next{0};
            for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                Tally mine;
                for (int q; (q = next++) < n * n;) {
                    const int x = q / n, y = q % n; if (x == y) continue;
                    std::vector<Card> rest; for (int i = 0; i < n; ++i) if (i != x && i != y) rest.push_back(base[i]);
                    // equal cards (same suit twice) give equal deals; skip repeats
                    if (std::find(base.begin(), base.begin() + x, base[x]) != base.begin() + x) continue;
                    { bool dup = false; for (int i = 0; i < y; ++i) dup |= i != x && base[i] == base[y]; if (dup) continue; }
                    std::sort(rest.begin(), rest.end());
                    do { std::vector<Card> d{base[x], base[y]}; d.insert(d.end(), rest.begin(), rest.end()); shapes[j].fn(d, shapes[j].runs, shapes[j].per, limit, mine, true); } while (std::next_permutation(rest.begin(), rest.end()));
                }
                std::lock_guard g(mu); merge(sum[j], mine);
            });
            pool.clear();
        }
    } else {
        for (int k = 0; k < T; ++k) pool.emplace_back([&, k] {
            std::mt19937_64 rng(seed * 1000 + std::uint64_t(k)); std::vector<Tally> mine(shapes.size());
            for (std::size_t i = std::size_t(k); std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < secs; ++i) {
                const auto& s = shapes[i % shapes.size()]; auto d = pack(s); std::shuffle(d.begin(), d.end(), rng); s.fn(d, s.runs, s.per, limit, mine[i % shapes.size()], i / shapes.size() % 4 == 0);
            }
            std::lock_guard g(mu); for (std::size_t i = 0; i < shapes.size(); ++i) merge(sum[i], mine[i]);
        });
        pool.clear();
    }
    std::printf("| Columns | Ranks | Runs/suits | Deep | Rows | Deals decided | Too large | Won |"); for (auto* n : kName) std::printf(" %s: lost/reached |", n); std::printf(" Positions | Lost | Support | beyond structural | Wrong | Order rule beyond support | No event claimed |\n|"); for (int i = 0; i < 15 + NM; ++i) std::printf("---:|"); std::puts("");
    std::uint64_t wrong = 0;
    for (std::size_t j = 0; j < shapes.size(); ++j) {
        const auto& s = shapes[j]; const auto& t = sum[j]; wrong += t.wrong;
        std::printf("| %d | %d | %d/%d | %d | %d | %lu | %lu | %lu |", s.nc, s.nr, s.runs, s.suits, s.per, (s.runs * s.nr - s.nc * s.per) / s.nc, t.games - t.large, t.large, t.won);
        for (int m = 0; m < NM; ++m) std::printf(" %lu/%lu |", t.lost[m], t.reach[m]);
        std::printf(" %lu | %lu | %lu | %lu | %lu | %lu | %lu |\n", t.positions, t.dead, t.bySupport, t.supportBeyond, t.wrong, t.orderBeyond, t.noEvent);
    }
    for (std::size_t j = 0; j < shapes.size(); ++j) for (int m = 0; m < NM; ++m) if (sum[j].lost[m]) std::printf("EX %d %d %d %s %s\n", shapes[j].nc, shapes[j].nr, shapes[j].runs, kName[m], sum[j].example[m].c_str());
    std::printf("wrong=%lu\n", wrong);
    return wrong ? 1 : 0;
}
