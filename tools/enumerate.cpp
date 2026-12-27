// Exact enumeration of all play up to the first event (emptied column or completed run), stock stage by stock stage.
// enumerate MAXSTATES THREADS [CAPACITYLIMIT=0] [CERTIFICATE_FOLDER] < lines "id deck"
// Every legal move is generated (Board::moves with all=true). A position is dropped only if the structural rule (and, if CAPACITYLIMIT > 0, the capacity
// rule) proves that no event can follow it. Kept positions are stored whole, 128 bytes, and compared byte for byte.
// Verdicts: LOST = proof that no event is ever possible. EVENT s = some line has an event at stage s and none has one earlier. LIMIT s = no event before stage s; nothing known from there on.
#include <atomic>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "spider/board.hpp"
#include "spider/capacity.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/stuck.hpp"
using namespace spider;
static const EvalTables kNoWeights = expandWeights(Weights{});
class Shard {
    static constexpr std::uint32_t CH = 256;
    std::vector<std::unique_ptr<Packed[]>> chunk; std::vector<std::uint32_t> table = std::vector<std::uint32_t>(64); std::uint32_t n = 0; std::mutex mu;
    static std::uint64_t hash(const Packed& p) { std::uint64_t w[16], h = 0; std::memcpy(w, &p, 128); for (auto x : w) h = mix64(h ^ x) + 0x9e37; return h; }
public:
    static std::uint32_t home(const Packed& p) { return std::uint32_t(hash(p) >> 52); }
    std::uint32_t size() const { return n; }
    const Packed& at(std::uint32_t i) const { return chunk[i / CH][i % CH]; }
    Packed get(std::uint32_t i) { std::lock_guard g(mu); return at(i); }  // chunk list may grow meanwhile
    bool add(const Packed& p) {
        std::lock_guard g(mu);
        if (n * 4ull >= table.size() * 3ull) {
            std::vector<std::uint32_t> t(table.size() * 2);
            for (std::uint32_t i = 0; i < n; ++i) { std::size_t j = hash(at(i)) & (t.size() - 1); while (t[j]) j = (j + 1) & (t.size() - 1); t[j] = i + 1; }
            table.swap(t);
        }
        std::size_t j = hash(p) & (table.size() - 1);
        for (; table[j]; j = (j + 1) & (table.size() - 1)) if (!std::memcmp(&at(table[j] - 1), &p, 128)) return false;
        if (n % CH == 0) chunk.push_back(std::make_unique_for_overwrite<Packed[]>(CH));
        chunk[n / CH][n % CH] = p; table[j] = ++n;
        return true;
    }
};
struct Set { static constexpr std::uint32_t N = 4096; std::vector<Shard> part{N}; std::atomic<std::size_t> n{0}; bool add(const Packed& p) { if (!part[Shard::home(p)].add(p)) return false; ++n; return true; } };
int main(int argc, char** a) {
    static_assert(sizeof(Packed) == 128);
    const std::size_t limit = std::size_t(atoll(a[1])), cap = argc > 3 ? std::size_t(atoll(a[3])) : 0; const int T = atoi(a[2]);
    std::string id, d;
    while (std::cin >> id >> d) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto el = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
        const auto p = initialPosition(parseDeck(d));
        Board<> root; root.init(p.stock, kNoWeights); root.load(p);
        const auto condemned = [&](const Board<>& b) {
            const Card* col[10]; int len[10];
            for (int c = 0; c < 10; ++c) { col[c] = b.card[c]; len[c] = b.len[c]; }
            const Card* stk = p.stock.data() + b.dealt * 10; const int rows = b.dealsLeft();
            return provablyStuck<10, 13>(col, len, stk, rows) || (cap && capacityProof<10, 13>(col, len, stk, rows, cap).unwinnable);
        };
        const auto t1 = argc > 4 ? std::make_unique<std::ofstream>(std::string(a[4]) + "/" + id + ".cert") : nullptr;
        if (t1) *t1 << "spiderloss 1\nclaim no-event\ndeck " << d << '\n';
        const auto write = [&](Set& x, int stage) {  // positions at the start of a stage, sorted so that neighbours share play
            if (!t1) return;
            std::vector<Packed> v; for (auto& q : x.part) for (std::uint32_t i = 0; i < q.size(); ++i) v.push_back(q.at(i));
            std::sort(v.begin(), v.end(), [](const Packed& l, const Packed& r) { return std::memcmp(&l, &r, 128) < 0; });
            *t1 << "stage " << stage << ' ' << v.size() << '\n';
            for (const auto& q : v) { const std::uint8_t* c = q.cards; for (int k = 0; k < 10; ++k) { *t1 << int(q.hidden[k]) << '|'; for (int i = 0; i < q.len[k]; ++i) *t1 << cardText(*c++); *t1 << (k < 9 ? '/' : '\n'); } }
        };
        auto now = std::make_unique<Set>(); std::size_t total = 0; std::string verdict = "LOST", row;
        { Packed s; std::memset(&s, 0, 128); root.save(s); if (!condemned(root)) now->add(s); }
        for (int stage = 0; stage <= 5 && now->n; ++stage) {
            auto next = std::make_unique<Set>(); const std::size_t start = now->n; write(*now, stage);
            std::vector<std::uint32_t> done(Set::N, 0);
            std::atomic<std::size_t> cut{0}, dealt{0}, cutDeal{0}; std::atomic<bool> event{false}, full{false};
            for (bool more = true; more && !event && !full;) {
                std::vector<std::uint32_t> to(Set::N); more = false;
                for (std::uint32_t k = 0; k < Set::N; ++k) { to[k] = now->part[k].size(); more |= to[k] > done[k]; }
                std::atomic<std::uint32_t> at{0};
                { std::vector<std::jthread> pool;
                for (int k = 0; k < T; ++k) pool.emplace_back([&] {
                    auto b = std::make_unique<Board<>>(root); Move mv[Board<>::kMaxMoves + 1]; Packed s; std::memset(&s, 0, 128); Undo u;
                    for (std::uint32_t q; (q = at++) < Set::N && !event && !full;) for (std::uint32_t j = done[q]; j < to[q] && !event && !full; ++j) {
                        b->load(now->part[q].get(j));
                        const int runs = b->done;
                        if (b->canDeal()) {
                            b->make(Move::deal(), u); ++dealt;
                            if (b->done > runs) event = true;
                            if (condemned(*b)) ++cutDeal; else { b->save(s); next->add(s); }
                            b->unmake(u);
                        }
                        const int n = b->moves(mv, true);
                        for (int m = 0; m < n; ++m) {
                            b->make(mv[m], u);
                            bool ev = b->done > runs; for (int c = 0; c < 10; ++c) ev |= !b->len[c];
                            if (ev) event = true; else if (condemned(*b)) ++cut; else { b->save(s); now->add(s); }
                            b->unmake(u);
                        }
                        if (now->n + next->n > limit) full = true;
                    }
                }); }
                done = to;
            }
            total += now->n;
            row = " stage " + std::to_string(stage) + ": start " + std::to_string(start) + " kept " + std::to_string(now->n) + " cut " + std::to_string(cut) + " | dealt " + std::to_string(dealt) + " condemned " + std::to_string(cutDeal) + " kept " + std::to_string(next->n);
            std::cout << "  " << id << row << " t=" << el() << std::endl;
            if (event) { verdict = "EVENT " + std::to_string(stage); break; }
            if (full) { verdict = "LIMIT " + std::to_string(stage); break; }
            now = std::move(next);
        }
        if (t1) *t1 << (verdict == "LOST" ? "end\n" : "incomplete, not a proof\n");
        std::cout << id << ' ' << verdict << " states=" << total << " s=" << el() << std::endl;
    }
}
