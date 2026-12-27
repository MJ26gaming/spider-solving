// Exact stage-by-stage enumeration up to the first event (empty column or completed run), pruned by the impossibility rules.
// layers MAXSTATES THREADS CHAINLIMIT [CAPACITYLIMIT=200] < lines "id deck".  Verdicts: LOST (proof), EVENT (a real line reaches an event), LIMIT (nothing known).
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_set>
#include <vector>
#include "spider/board.hpp"
#include "spider/capacity.hpp"
#include "spider/chain.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
struct PHash { std::size_t operator()(const Packed& p) const { std::uint64_t w[16], h = 0; std::memcpy(w, &p, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; return h; } };
struct Set {
    static constexpr int N = 1024;
    std::vector<std::unordered_set<Packed, PHash>> part{N}; std::unique_ptr<std::mutex[]> mu{new std::mutex[N]};
    bool add(const Packed& p) { const auto h = PHash{}(p) >> 54; std::lock_guard g(mu[h]); return part[h].insert(p).second; }
};
int main(int argc, char** a) {
    const std::size_t limit = std::size_t(atoll(a[1])); const int T = atoi(a[2]); const std::size_t cl = std::size_t(atoll(a[3])), cap = argc > 4 ? std::size_t(atoll(a[4])) : 200;
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto p = initialPosition(parseDeck(d));
        Board<> root; root.init(p.stock, kNoWeights); root.load(p);
        std::vector<Packed> layer(1); root.save(layer[0]);
        std::string verdict = "LOST"; std::size_t total = 0;
        for (int stage = 0; stage <= 5 && !layer.empty(); ++stage) {
            Set seen, nextSet; std::vector<Packed> frontier, next; std::mutex mu;
            for (auto& s : layer) if (seen.add(s)) frontier.push_back(s);
            std::atomic<std::size_t> count{frontier.size()}, cutIn{0}, cutDeal{0}, dealt{0}; std::atomic<bool> event{false}, full{false};
            const std::size_t start = frontier.size();
            while (!frontier.empty() && !event && !full) {
                std::vector<Packed> fresh; std::atomic<std::size_t> at{0};
                { std::vector<std::jthread> pool;
                for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                    auto b = std::make_unique<Board<>>(root); Move mv[Board<>::kMaxMoves + 1]; std::vector<Packed> mine, deals; Packed s; Undo u;
                    const auto condemned = [&] {
                        const Card* col[10]; int len[10];
                        for (int c = 0; c < 10; ++c) { col[c] = b->card[c]; len[c] = b->len[c]; }
                        const Card* stk = p.stock.data() + b->dealt * 10; const int rows = b->dealsLeft();
                        return provablyStuck<10, 13>(col, len, stk, rows) || (cap && capacityProof<10, 13>(col, len, stk, rows, cap).unwinnable) || (cl && chainProof<10, 13>(col, len, stk, rows, cl).unwinnable);
                    };
                    for (std::size_t i; (i = at.fetch_add(64)) < frontier.size() && !event && !full;) for (std::size_t j = i; j < std::min(i + 64, frontier.size()); ++j) {
                        b->load(frontier[j]);
                        const int done = b->done;
                        if (b->canDeal()) {
                            b->make(Move::deal(), u);
                            if (b->done > done) event = true;
                            b->save(s); ++dealt;
                            if (condemned()) ++cutDeal; else if (nextSet.add(s)) deals.push_back(s);
                            b->unmake(u);
                        }
                        const int n = b->moves(mv, true);
                        for (int m = 0; m < n; ++m) {
                            b->make(mv[m], u);
                            bool ev = b->done > done; for (int c = 0; c < 10; ++c) ev |= !b->len[c];
                            if (ev) event = true;
                            else { b->save(s); if (seen.add(s)) { if (++count > limit) full = true; if (b->dealsLeft() == 0 && condemned()) ++cutIn; else mine.push_back(s); } }
                            b->unmake(u);
                        }
                    }
                    std::lock_guard g(mu); fresh.insert(fresh.end(), mine.begin(), mine.end()); next.insert(next.end(), deals.begin(), deals.end());
                }); }
                frontier.swap(fresh);
            }
            total += count;
            std::cout << "  " << id << " stage " << stage << ": start " << start << " reachable " << count << " cut " << cutIn << " | dealt " << dealt << " condemned " << cutDeal << " kept " << next.size()
                      << " t=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
            if (event) { verdict = "EVENT"; break; }
            if (full) { verdict = "LIMIT"; break; }
            layer.swap(next);
        }
        std::cout << id << ' ' << verdict << " states=" << total << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
