// firstevent THREADS BLOCK MAXBLOCK MAXNEXT < "id deck": can any column ever be emptied or run completed? Same proof as tools/enumerate, with far less memory.
// Stage by stage: the starting positions of a stage are taken in blocks of BLOCK neighbours; each block's play inside the stage is listed on its own and thrown away. Only the starting positions of the next stage are kept.
// A position is dropped only if the structural rule condemns it. All positions are compared in full. Positions shared by blocks are walked again, never missed.
// 5th argument SAMPLE: cost estimate only. Each stage continues from SAMPLE random starts, 6th argument: folder for the sampled starts (for tools/supportpos). Prints ESTIMATE, never a verdict.
// 7th argument SUPPORT: before a stage is walked, starts that the support rule (docs/exact_search.md) condemns within SUPPORT abstract states are dropped. The rule proves that the position cannot be won; only if its abstract search meets no event either does it prove that no event can follow. The two are counted apart: LOST-NO-EVENT and LOST (cannot be won, an event is not excluded). Reaching the limit drops nothing.
// 8th argument ORDER=1: both rules also use that face-down cards leave a column one at a time (docs/proofs.md, order rule).
// Verdicts: LOST-NO-EVENT proof that no event is possible; LOST proof that the deal cannot be won; EVENT s with the position; LIMIT s: a block exceeded MAXBLOCK positions or the next stage MAXNEXT; nothing known from there on.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
#include "spider/support.hpp"
using namespace spider;
using B = Board<>;
// Compact lossless form: lengths and hidden counts in 10 + 10 bytes, then the cards. The stage is common to a whole set.
static std::string shrink(const Packed& p) { int n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(std::size_t(20 + n), 0); for (int c = 0; c < 10; ++c) { s[std::size_t(c)] = char(p.len[c]); s[std::size_t(10 + c)] = char(p.hidden[c]); } std::memcpy(s.data() + 20, p.cards, std::size_t(n)); return s; }
static Packed grow(const std::string& s, int stage) { Packed p; std::memset(&p, 0, sizeof p); for (int c = 0; c < 10; ++c) { p.len[c] = decltype(p.len[c] + 0)(s[std::size_t(c)]); p.hidden[c] = decltype(p.hidden[c] + 0)(s[std::size_t(10 + c)]); } std::memcpy(p.cards, s.data() + 20, s.size() - 20); p.dealt = std::uint8_t(stage); p.done = 0; return p; }
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
int main(int argc, char** a) {
    const std::size_t sample = argc > 5 ? std::size_t(atoll(a[5])) : 0; bool sampled = false; const std::size_t support = argc > 7 ? std::size_t(atoll(a[7])) : 0;
    const bool order = argc > 8 && atoi(a[8]);
    const int T = atoi(a[1]); const std::size_t block = std::size_t(atoll(a[2])), maxBlock = std::size_t(atoll(a[3])), maxNext = std::size_t(atoll(a[4])); static const EvalTables none = expandWeights(Weights{});
    std::string id, deck;
    while (std::cin >> id >> deck) {
        const auto t0 = std::chrono::steady_clock::now(); const auto p = initialPosition(parseDeck(deck)); std::string verdict; std::atomic<std::size_t> total{0}; std::size_t mayEvent = 0;
        std::vector<std::string> layer; { B b; b.init(p.stock, none); b.load(p); Packed s; b.saveCanonical(s); layer.push_back(shrink(s)); }
        for (int stage = 0; stage <= 5 && verdict.empty(); ++stage) {
            if (support && stage) {
                std::atomic<std::size_t> i{0}, lost{0}, limit{0}, states{0}, ev{0}; const std::size_t before = layer.size(); std::vector<char> gone(before);
                { std::vector<std::jthread> pool; for (int k = 0; k < T; ++k) pool.emplace_back([&] { for (std::size_t j; (j = i++) < before;) {
                    if (j % 1000000 == 999999) std::cerr << "  " << id << " stage " << stage << " support " << j + 1 << '/' << before << " condemned " << lost << " without excluding an event " << ev << " t=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
                    const auto p1 = grow(layer[j], stage); std::vector<Card> cards[10]; const Card* col[10]; int len[10]; std::size_t at0 = 20;
                    for (int c = 0; c < 10; ++c) { len[c] = p1.len[c]; for (int q = 0; q < len[c]; ++q) cards[c].push_back(Card(layer[j][at0++])); col[c] = cards[c].data(); }
                    const auto r = supportProof<10, 13>(col, len, p.stock.data() + stage * 10, 5 - stage, support, order ? b->hidden : nullptr); states += r.states; if (r.lost) { gone[j] = 1; ++lost; ev += r.event; } else if (r.limit) ++limit; } }); }
                std::size_t w = 0; for (std::size_t j = 0; j < before; ++j) if (!gone[j]) { if (w != j) layer[w] = std::move(layer[j]); ++w; } layer.resize(w); layer.shrink_to_fit(); mayEvent += ev;
                std::cout << "  " << id << " stage " << stage << ": support rule condemns " << lost << " of " << before << " starts (" << ev << " of these without excluding an event), over limit " << limit << ", abstract states " << states << std::endl;
                if (layer.empty()) { verdict = sampled ? "ESTIMATE no survivors in the sample" : mayEvent ? "LOST" : "LOST-NO-EVENT"; break; }
            }
            constexpr int SH = 256; std::vector<std::unordered_set<std::string, Hash>> next(SH); std::vector<std::mutex> lock(SH); std::atomic<std::size_t> at{0}, kept{0}, walked{0}, cut{0}, condemned{0}, biggest{0}, doneBlocks{0}; std::atomic<int> stop{0}; std::string where; std::mutex mu;
            const Card* stock = p.stock.data() + stage * 10; const std::size_t blocks = (layer.size() + block - 1) / block;
            const auto stuck = [&](const B& b, const Card* rest, int left) { const Card* col[10]; int len[10]; for (int c = 0; c < 10; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; } return order ? Support<10, 13>(col, len, rest, left, b.hidden).stuck() : provablyStuck<10, 13>(col, len, rest, left); };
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
            if (stop == 1) verdict = "EVENT " + std::to_string(stage) + "\n" + where; else if (stop) verdict = "LIMIT " + std::to_string(stage) + (stop == 2 ? " block" : " next"); else if (!kept) verdict = sampled ? "ESTIMATE no survivors in the sample" : mayEvent ? "LOST" : "LOST-NO-EVENT";
            layer.clear(); layer.reserve(kept); for (auto& s : next) { while (!s.empty()) layer.push_back(std::move(s.extract(s.begin()).value())); } std::sort(layer.begin(), layer.end());
            if (sample && layer.size() > sample) { sampled = true; std::mt19937_64 g(1); std::shuffle(layer.begin(), layer.end(), g); layer.resize(sample); std::sort(layer.begin(), layer.end()); }
            if (sample && argc > 6 && a[6][0] != '-' && stage < 5 && !layer.empty()) {
                std::ofstream f(std::string(a[6]) + "/" + id + "_" + std::to_string(stage + 1) + ".cert"); f << "deck " << deck << "\nstage " << stage + 1 << ' ' << layer.size() << '\n';
                for (auto& s : layer) { std::size_t k = 20; for (int c = 0; c < 10; ++c) { if (c) f << '/'; f << int(s[std::size_t(10 + c)]) << '|'; for (int j = 0; j < s[std::size_t(c)]; ++j) f << cardText(Card(s[k++])); } f << '\n'; } }
        }
        std::cout << id << ' ' << verdict << " walked=" << total << " s=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
    }
}
