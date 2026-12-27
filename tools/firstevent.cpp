// firstevent THREADS BLOCK MAXBLOCK MAXNEXT < "id deck": can any column ever be emptied or run completed? Same proof as tools/enumerate, with far less memory.
// Stage by stage: the starting positions of a stage are taken in blocks of BLOCK neighbours; each block's play inside the stage is listed on its own and thrown away. Only the starting positions of the next stage are kept.
// A position is dropped only if the structural rule condemns it. All positions are compared in full. Positions shared by blocks are walked again, never missed.
// Verdicts: LOST proof that no event is possible; EVENT s with the position; LIMIT s: a block exceeded MAXBLOCK positions or the next stage MAXNEXT; nothing known from there on.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
using B = Board<>;
// Compact lossless form: lengths and hidden counts in 10 + 10 bytes, then the cards. The stage is common to a whole set.
static std::string shrink(const Packed& p) { int n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(std::size_t(20 + n), 0); for (int c = 0; c < 10; ++c) { s[std::size_t(c)] = char(p.len[c]); s[std::size_t(10 + c)] = char(p.hidden[c]); } std::memcpy(s.data() + 20, p.cards, std::size_t(n)); return s; }
static Packed grow(const std::string& s, int stage) { Packed p; std::memset(&p, 0, sizeof p); for (int c = 0; c < 10; ++c) { p.len[c] = decltype(p.len[c] + 0)(s[std::size_t(c)]); p.hidden[c] = decltype(p.hidden[c] + 0)(s[std::size_t(10 + c)]); } std::memcpy(p.cards, s.data() + 20, s.size() - 20); p.dealt = std::uint8_t(stage); p.done = 0; return p; }
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
int main(int, char** a) {
    const int T = atoi(a[1]); const std::size_t block = std::size_t(atoll(a[2])), maxBlock = std::size_t(atoll(a[3])), maxNext = std::size_t(atoll(a[4])); static const EvalTables none = expandWeights(Weights{});
    std::string id, deck;
    while (std::cin >> id >> deck) {
        const auto t0 = std::chrono::steady_clock::now(); const auto p = initialPosition(parseDeck(deck)); std::string verdict; std::atomic<std::size_t> total{0};
        std::vector<std::string> layer; { B b; b.init(p.stock, none); b.load(p); Packed s; b.saveCanonical(s); layer.push_back(shrink(s)); }
        for (int stage = 0; stage <= 5 && verdict.empty(); ++stage) {
            constexpr int SH = 256; std::vector<std::unordered_set<std::string, Hash>> next(SH); std::vector<std::mutex> lock(SH); std::atomic<std::size_t> at{0}, kept{0}, walked{0}, cut{0}, condemned{0}, biggest{0}, doneBlocks{0}; std::atomic<int> stop{0}; std::string where; std::mutex mu;
            const Card* stock = p.stock.data() + stage * 10; const std::size_t blocks = (layer.size() + block - 1) / block;
            const auto stuck = [&](const B& b, const Card* rest, int left) { const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; } return provablyStuck<10, 13>(col, len, rest, left); };
            { std::vector<std::jthread> pool; for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                auto b = std::make_unique<B>(); b->init(p.stock, none); Move mv[B::kMaxMoves + 1]; Undo u;
                for (std::size_t q; !stop && (q = at++) < blocks;) {
                    std::unordered_set<std::string, Hash> seen; std::vector<const std::string*> todo;
                    for (std::size_t i = q * block; i < std::min(layer.size(), (q + 1) * block); ++i) { auto [it, f] = seen.insert(layer[i]); if (f) todo.push_back(&*it); }
                    while (!todo.empty() && !stop) {
                        const std::string& s = *todo.back(); todo.pop_back(); b->load(grow(s, stage));
                        int e = b->done; for (int c = 0; c < 10; ++c) e += !b->len[c];
                        if (e) { std::lock_guard g(mu); if (!stop.exchange(1)) where = b->position().text(); break; }
                        if (stuck(*b, stock, 5 - stage)) { ++cut; continue; }
                        if (seen.size() > maxBlock) { stop = 2; break; }
                        const int n = b->moves(mv, true);
                        if (stage < 5) { b->make(Move::deal(), u); bool ev = b->done; if (ev) { std::lock_guard g(mu); if (!stop.exchange(1)) where = b->position().text(); }
                            else if (stuck(*b, stock + 10, 4 - stage)) ++condemned;
                            else { Packed w; b->saveCanonical(w); auto x = shrink(w); const auto h = Hash{}(x) >> 56; std::lock_guard g(lock[h]); if (next[h].insert(std::move(x)).second && ++kept > maxNext) stop = 3; }
                            b->unmake(u); }
                        for (int m = 0; m < n; ++m) { b->make(mv[m], u); Packed w; b->saveCanonical(w); if (b->done) { std::lock_guard g(mu); if (!stop.exchange(1)) where = b->position().text(); } auto [it, f] = seen.insert(shrink(w)); if (f) todo.push_back(&*it); b->unmake(u); }
                    }
                    walked += seen.size(); auto o = biggest.load(); while (o < seen.size() && !biggest.compare_exchange_weak(o, seen.size())); const auto d = ++doneBlocks;
                    if (d % std::max<std::size_t>(1, blocks / 20) == 0) { std::lock_guard g(mu); std::cerr << "  " << id << " stage " << stage << " block " << d << '/' << blocks << " walked " << walked << " biggest " << biggest << " next " << kept << " t=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl; }
                } }); }
            total += walked; std::cout << "  " << id << " stage " << stage << ": starts " << layer.size() << " walked " << walked << " cut " << cut << " condemned-after-deal " << condemned << " next " << kept << " largest-block " << biggest << std::endl;
            if (stop == 1) verdict = "EVENT " + std::to_string(stage) + "\n" + where; else if (stop) verdict = "LIMIT " + std::to_string(stage) + (stop == 2 ? " block" : " next"); else if (!kept) verdict = "LOST";
            layer.clear(); layer.reserve(kept); for (auto& s : next) { while (!s.empty()) layer.push_back(std::move(s.extract(s.begin()).value())); } std::sort(layer.begin(), layer.end());
        }
        std::cout << id << ' ' << verdict << " walked=" << total << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
