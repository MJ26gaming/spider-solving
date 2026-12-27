// Adversarial checks of the impossibility rules.
//   reduced <seconds> <threads> <seed> [state limit] [first shape]   whole position graphs of small games; every condemned position is checked
//   trajectories <threads>               stdin "deck<TAB>solution": no position on a winning line may be condemned
#include <atomic>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/capacity.hpp"
#include "spider/chain.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
struct Tally { std::uint64_t games = 0, undecided = 0, winnable = 0, positions = 0, stuck = 0, capacity = 0, chain = 0, onlyChain = 0, dead = 0, bad = 0; };
struct PHash { std::size_t operator()(const Packed& p) const { std::uint64_t w[16], h = 0; std::memcpy(w, &p, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; return h; } };

template <int NC, int NR>
void game(std::mt19937_64& rng, int runs, int suits, int perColumn, std::size_t limit, Tally& t, std::mutex& mu) {
    std::vector<Card> d;
    for (int s = 0; s < runs; ++s) for (int r = 1; r <= NR; ++r) d.push_back(makeCard(s % suits, r));
    std::shuffle(d.begin(), d.end(), rng);
    Position p; p.columns.resize(NC); p.hidden.assign(NC, perColumn - 1);
    for (int i = 0; i < NC * perColumn; ++i) p.columns[i % NC].push_back(d[i]);
    p.stock.assign(d.begin() + NC * perColumn, d.end());
    if (p.stock.size() % NC) throw std::logic_error("bad shape");
    auto b = std::make_unique<Board<NC, NR>>();
    b->init(p.stock, kNoWeights); b->load(p);
    std::unordered_map<Packed, std::uint32_t, PHash> index;
    std::vector<Packed> states;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> edges;
    std::vector<char> event, win;
    auto add = [&](const Packed& s) { auto [it, fresh] = index.emplace(s, std::uint32_t(states.size())); if (fresh) { states.push_back(s); event.push_back(0); win.push_back(0); } return it->second; };
    Packed s; b->save(s); add(s);
    auto mv = std::make_unique<Move[]>(Board<NC, NR>::kMaxMoves + 1);
    ++t.games;
    for (std::uint32_t i = 0; i < states.size(); ++i) {
        if (states.size() > limit) { ++t.undecided; return; }  // excluded: never counted as a check
        b->load(Packed(states[i]));
        bool ev = false;
        for (int c = 0; c < NC; ++c) ev |= !b->len[c];
        int n = b->moves(mv.get(), true);
        if (b->canDeal()) mv[n++] = Move::deal();
        const int done = b->done;
        for (int j = 0; j < n; ++j) { Undo u; b->make(mv[j], u); ev |= b->done > done; b->save(s); b->unmake(u); edges.emplace_back(add(s), i); }
        event[i] = ev; win[i] = done == runs;
    }
    // Backward closure: can an event (column emptied or run completed) / a win still happen?
    std::vector<std::uint32_t> head(states.size() + 1), from(edges.size());
    for (auto& e : edges) ++head[e.first + 1];
    for (std::size_t i = 0; i < states.size(); ++i) head[i + 1] += head[i];
    { auto at = head; for (auto& e : edges) from[at[e.first]++] = e.second; }
    for (auto* flag : {&event, &win}) {
        std::vector<std::uint32_t> todo;
        for (std::uint32_t i = 0; i < states.size(); ++i) if ((*flag)[i]) todo.push_back(i);
        while (!todo.empty()) { auto i = todo.back(); todo.pop_back(); for (auto k = head[i]; k < head[i + 1]; ++k) if (!(*flag)[from[k]]) { (*flag)[from[k]] = 1; todo.push_back(from[k]); } }
    }
    t.winnable += win[0];
    for (std::uint32_t i = 0; i < states.size(); ++i) {
        b->load(states[i]);
        const Card* col[NC]; int len[NC];
        for (int c = 0; c < NC; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
        const Card* stk = p.stock.data() + b->dealt * NC;
        const bool x = provablyStuck<NC, NR>(col, len, stk, b->dealsLeft());
        const bool y = capacityProof<NC, NR>(col, len, stk, b->dealsLeft(), 20000).unwinnable;
        const bool z = chainProof<NC, NR>(col, len, stk, b->dealsLeft(), 20000).unwinnable;
        t.chain += z; t.onlyChain += z && !x && !y;
        ++t.positions; t.stuck += x; t.capacity += y; t.dead += !event[i];
        if ((x || y || z) && (event[i] || win[i])) {
            if (t.bad++ == 0) { std::lock_guard g(mu); std::printf("COUNTEREXAMPLE stuck=%d capacity=%d chain=%d event=%d win=%d %s\n", x, y, z, event[i], win[i], b->position().text().c_str()); }
        }
    }
}

static int reduced(double seconds, int threads, std::uint64_t seed, std::size_t limit, int first) {
    using Fn = void (*)(std::mt19937_64&, int, int, int, std::size_t, Tally&, std::mutex&);
    struct Shape { const char* name; Fn fn; int runs, suits, per; };
    const Shape shapes[] = {
        {"3 columns, 4 ranks, 3 runs/3 suits, 3 deep, 1 deal", game<3, 4>, 3, 3, 3}, {"3 columns, 4 ranks, 3 runs/3 suits, 2 deep, 2 deals", game<3, 4>, 3, 3, 2},
        {"3 columns, 3 ranks, 4 runs/2 suits, 2 deep, 2 deals", game<3, 3>, 4, 2, 2}, {"3 columns, 5 ranks, 3 runs/3 suits, 3 deep, 2 deals", game<3, 5>, 3, 3, 3},
        {"3 columns, 6 ranks, 2 runs/2 suits, 3 deep, 1 deal", game<3, 6>, 2, 2, 3}, {"3 columns, 6 ranks, 2 runs/2 suits, 2 deep, 2 deals", game<3, 6>, 2, 2, 2},
        {"3 columns, 5 ranks, 3 runs/2 suits, 2 deep, 3 deals", game<3, 5>, 3, 2, 2}, {"4 columns, 4 ranks, 3 runs/3 suits, 2 deep, 1 deal", game<4, 4>, 3, 3, 2},
        {"4 columns, 4 ranks, 4 runs/2 suits, 2 deep, 2 deals", game<4, 4>, 4, 2, 2}, {"4 columns, 4 ranks, 4 runs/4 suits, 3 deep, 1 deal", game<4, 4>, 4, 4, 3},
        {"4 columns, 5 ranks, 4 runs/4 suits, 3 deep, 2 deals", game<4, 5>, 4, 4, 3}, {"4 columns, 6 ranks, 2 runs/2 suits, 2 deep, 1 deal", game<4, 6>, 2, 2, 2},
        {"4 columns, 7 ranks, 4 runs/2 suits, 4 deep, 3 deals", game<4, 7>, 4, 2, 4}, {"5 columns, 5 ranks, 3 runs/3 suits, 2 deep, 1 deal", game<5, 5>, 3, 3, 2},
        {"5 columns, 5 ranks, 4 runs/2 suits, 2 deep, 2 deals", game<5, 5>, 4, 2, 2}, {"5 columns, 5 ranks, 4 runs/2 suits, 3 deep, 1 deal", game<5, 5>, 4, 2, 3},
    };
    constexpr int N = int(std::size(shapes));
    std::vector<Tally> sum(N);
    std::mutex mu;
    std::vector<std::jthread> pool;
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < threads; ++k) pool.emplace_back([&, k] {
        std::mt19937_64 rng(seed * 1000 + std::uint64_t(k));
        std::vector<Tally> mine(N);
        for (int i = first + k; std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < seconds; ++i) {
            const int j = first + (i - first) % (N - first);
            const auto& s = shapes[j];
            s.fn(rng, s.runs, s.suits, s.per, limit, mine[j], mu);
        }
        std::lock_guard g(mu);
        for (int i = 0; i < N; ++i) { auto &a = sum[i], &b = mine[i]; a.games += b.games; a.undecided += b.undecided; a.winnable += b.winnable; a.positions += b.positions; a.stuck += b.stuck; a.capacity += b.capacity; a.chain += b.chain; a.onlyChain += b.onlyChain; a.dead += b.dead; a.bad += b.bad; }
    });
    pool.clear();
    std::printf("| Shape | Games | Excluded (too large) | Decided | Winnable | Positions checked | No event possible | Condemned: structural | Condemned: capacity | Condemned: chain | by chain only | Wrong |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|\n");
    Tally z;
    auto line = [](const char* n, const Tally& a) { std::printf("| %s | %lu | %lu | %lu | %lu | %lu | %lu | %lu | %lu | %lu | %lu | %lu |\n", n, a.games, a.undecided, a.games - a.undecided, a.winnable, a.positions, a.dead, a.stuck, a.capacity, a.chain, a.onlyChain, a.bad); };
    for (int i = first; i < N; ++i) {
        const auto& a = sum[i];
        line(shapes[i].name, a);
        z.games += a.games; z.undecided += a.undecided; z.winnable += a.winnable; z.positions += a.positions; z.stuck += a.stuck; z.capacity += a.capacity; z.chain += a.chain; z.onlyChain += a.onlyChain; z.dead += a.dead; z.bad += a.bad;
    }
    line("Total", z);
    return z.bad ? 1 : 0;
}

static int trajectories(int threads) {
    std::vector<std::pair<std::string, std::string>> in;
    for (std::string l; std::getline(std::cin, l);) { auto t = l.find('\t'); in.emplace_back(l.substr(0, t), l.substr(t + 1)); }
    std::atomic<std::size_t> next{0}; std::atomic<std::uint64_t> pos{0}, bad{0};
    std::vector<std::jthread> pool;
    for (int k = 0; k < threads; ++k) pool.emplace_back([&] {
        auto b = std::make_unique<Board<>>();
        for (std::size_t i; (i = next++) < in.size();) {
            const auto p = initialPosition(parseDeck(in[i].first));
            b->init(p.stock, kNoWeights); b->load(p);
            for (Move m : parseMoves(in[i].second)) {
                const Card* col[10]; int len[10];
                for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
                const Card* stk = p.stock.data() + b->dealt * 10;
                ++pos;
                if (provablyStuck<10, 13>(col, len, stk, b->dealsLeft()) || capacityProof<10, 13>(col, len, stk, b->dealsLeft(), 300).unwinnable || chainProof<10, 13>(col, len, stk, b->dealsLeft(), 300).unwinnable)
                    if (bad++ == 0) std::printf("COUNTEREXAMPLE %s\n", b->position().text().c_str());
                Undo u; b->make(m, u);
            }
        }
    });
    pool.clear();
    std::printf("winning lines=%zu positions=%lu condemned=%lu\n", in.size(), pos.load(), bad.load());
    return bad ? 1 : 0;
}
int main(int argc, char** argv) {
    const std::string c = argc > 1 ? argv[1] : "";
    if (c == "reduced") return reduced(atof(argv[2]), atoi(argv[3]), std::uint64_t(atoll(argv[4])), argc > 5 ? std::size_t(atoll(argv[5])) : 60000, argc > 6 ? atoi(argv[6]) : 0);
    if (c == "trajectories") return trajectories(atoi(argv[2]));
    return 2;
}
