// lastrow EARLYLIMIT SUPPORT LOCALLIMIT THREADS < "id deck": for deals whose first event can only come after the last stock row.
// 1. Lists every position reachable before the last row (complete, byte-for-byte comparison, positions condemned by the structural rule dropped; gives up at EARLYLIMIT).
// 2. Every position right after the last row must then be condemned: by the structural rule, by the support rule, or by a complete listing of its play with both rules. The first one that resists ends the deal.
// LOST is a proof. "events" counts starting positions from which a listing met an empty column or a run. early: listing too large; resists: one start undecided; win: found a win.
#include <atomic>
#include <algorithm>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_set>
#include "spider/closure.hpp"
#include "spider/deal.hpp"
using namespace spider;
struct H { std::size_t operator()(const std::string& s) const { return std::hash<std::string>{}(s); } };
int main(int, char** a) {
    const std::size_t early = std::size_t(atoll(a[1])), support = std::size_t(atoll(a[2])), local = std::size_t(atoll(a[3]));
    std::vector<std::pair<std::string, std::string>> in; for (std::string i, d; std::cin >> i >> d;) in.emplace_back(i, d);
    std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int k = 0; k < atoi(a[4]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) {
        const auto p = initialPosition(parseDeck(in[i].second)); static const EvalTables none = expandWeights(Weights{});
        auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p);
        std::unordered_set<std::string> seen; std::vector<const std::string*> list, starts; bool event = false;
        const auto visit = [&] { Packed s; b->saveCanonical(s); auto [it, fresh] = seen.emplace(reinterpret_cast<const char*>(&s), sizeof s); if (fresh) (b->dealt == 5 ? starts : list).push_back(&*it); };
        const auto load = [&](const std::string& s) { Packed q; std::memcpy(&q, s.data(), sizeof q); b->load(q); };
        visit(); Move mv[Board<>::kMaxMoves + 1]; Undo u; std::size_t stuck = 0; const char* out = nullptr;
        const auto sides = [&](const Card** col, int* len) { int e = 0; for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; e += !len[c]; } return e; };
        const Card* col[10]; int len[10];
        for (std::size_t j = 0; j < list.size(); ++j) {
            if (seen.size() > early) { out = "early"; break; }
            load(*list[j]); if (sides(col, len) || b->done) { event = true; out = "earlyevent"; break; }
            if (provablyStuck<10, 13>(col, len, p.stock.data() + b->dealt * 10, b->dealsLeft())) { ++stuck; continue; }
            int n = b->moves(mv, true); if (b->canDeal()) mv[n++] = Move::deal();
            for (int m = 0; m < n; ++m) { b->make(mv[m], u); visit(); b->unmake(u); }
        }
        std::size_t s1 = 0, s2 = 0, s3 = 0, ev = 0, work = 0; int em = 0, ru = 0, hid = 99;
        if (!out) { std::mt19937 g(1); std::shuffle(starts.begin(), starts.end(), g);
            for (const auto* s : starts) {
                load(*s); const int e = sides(col, len);
                if (!e && provablyStuck<10, 13>(col, len, p.stock.data() + 50, 0)) { ++s1; continue; }
                if (supportProof<10, 13>(col, len, p.stock.data() + 50, 0, support).lost) { ++s2; continue; }
                const Closure r = closure(b->position(), local, 200); work += r.states; em = std::max(em, r.empties); ru = std::max(ru, r.runs); hid = std::min(hid, r.hidden); ev += r.empties || r.runs;
                if (r.win) { out = "win"; break; } if (!r.lost()) { out = "resists"; break; } ++s3;
            } }
        if (!out) out = "LOST";
        if (std::strcmp(out, "early")) { std::lock_guard g(mu); std::cout << in[i].first << ' ' << out << " before=" << list.size() << " starts=" << starts.size() << " stuck=" << s1 << " unsupported=" << s2 << " listed=" << s3 << " events=" << ev << " empties=" << em << " runs=" << ru << " hidden=" << hid << " work=" << work << std::endl; }
    } });
}
