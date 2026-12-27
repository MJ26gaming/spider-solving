// descend_test random N SEED THREADS: random positions of the theorem's form (gaps, mixed suits, face-down cards; 1 to 8 runs left), won by the construction, every move checked for legality by a plain reference here.
// descend_test gaps N SEED THREADS: as stacked, for the generalised corollary (settleGaps).
// Every random test gives half of its positions long suited stretches, so that runs complete early in the induction.
// descend_test stacked N SEED THREADS: the same after putting whole columns on top of others where that makes an inversion, for the corollary with two or more empty columns.
// descend_test lines THREADS < "id deck moves" (winning lines): first position of each line that the old theorem, the new theorem, the old greedy finisher and the new one settle. Completed lines are printed with "LINE" if a 3rd argument is given.
#include <atomic>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
#include "spider/deal.hpp"
#include "spider/descend.hpp"
#include "spider/finish.hpp"
#include "spider/reference.hpp"
#include "spider/verifier.hpp"
using namespace spider;
static const EvalTables none = expandWeights(Weights{});
struct Plain {  // own rules, no shared code with Board
    std::vector<int> col[10]; int down[10] = {}, runs = 0;  // card = suit * 16 + rank, 1 .. 13
    bool move(int f, int t, int n) {
        auto &a = col[f], &z = col[t]; if (f == t || n < 1 || n > int(a.size()) - down[f]) return false;
        for (std::size_t i = a.size() - std::size_t(n) + 1; i < a.size(); ++i) if (a[i] != a[i - 1] - 1) return false;
        if (!z.empty() && z.back() % 16 != a[a.size() - std::size_t(n)] % 16 + 1) return false;
        z.insert(z.end(), a.end() - n, a.end()); a.resize(a.size() - std::size_t(n)); if (!a.empty() && down[f] == int(a.size())) --down[f];
        if (int(z.size()) - down[t] >= 13) { bool r = true; for (int i = 1; i <= 13; ++i) r &= z[z.size() - std::size_t(i)] == (z.back() & ~15) + i; if (r) { ++runs; z.resize(z.size() - 13); if (!z.empty() && down[t] == int(z.size())) --down[t]; } }
        return true;
    }
};
int main(int argc, char** a) {
    const std::string mode = a[1]; const bool general = mode == "gaps", stacked = mode == "stacked" || general;
    if (stacked || mode == "random") {
        std::atomic<long> removed[14] = {}, inSwap{0}, beyond{0};
        std::atomic<long> applies[9] = {}, three{0};
        const long N = atol(a[2]); std::atomic<long> next{0}, bad{0}, skipped{0}, byRuns[9] = {}, gapped{0}, withHidden{0}, longest{0}; std::vector<std::jthread> pool;
        for (int k = 0; k < atoi(a[4]); ++k) pool.emplace_back([&, k] { std::mt19937_64 g(std::uint64_t(atoi(a[3])) * 1000 + std::uint64_t(k)); auto b = std::make_unique<Board<>>(); const std::vector<Card> stock;
            while (next++ < N) {
                const int q = 1 + int(g() % 8); std::vector<int> suits; for (int s = 0; s < 8; ++s) suits.push_back(s % 4); std::shuffle(suits.begin(), suits.end(), g); suits.resize(std::size_t(q));
                Plain p; bool ok = true; const int columns = std::max(q, 1 + int(g() % 9));  // a rank occurs q times, each in another column
                if (columns > 9) { ++skipped; continue; }
                const bool suited = g() % 2; std::vector<int> c; for (int i = 0; i < columns; ++i) c.push_back(i);
                for (int r = 13; r >= 1; --r) { if (r == 13 || !suited || g() % 8 == 0) { std::shuffle(c.begin(), c.end(), g); if (r == 13 || g() % 2) std::shuffle(suits.begin(), suits.end(), g); } for (int i = 0; i < q; ++i) p.col[c[std::size_t(i)]].push_back(suits[std::size_t(i)] * 16 + r); }
                if (stacked) for (int t = 0, w = 1 + int(g() % 3); t < 12 && w; ++t) { const std::size_t f = g() % 10, z = g() % 10; auto &x = p.col[f], &y = p.col[z]; if (f == z || x.empty() || y.empty() || y.back() % 16 > x[0] % 16) continue; y.insert(y.end(), x.begin(), x.end()); x.clear(); --w; }
                Position s; bool gap = false; int hid = 0;
                for (int c = 0; c < 10; ++c) { auto& x = p.col[c]; if (!x.empty()) p.down[c] = g() % 2 ? int(g() % x.size()) : 0; hid += p.down[c]; for (std::size_t i = 1; i < x.size(); ++i) gap |= x[i - 1] % 16 != x[i] % 16 + 1;
                    for (int i = p.down[c]; i + 13 <= int(x.size()); ++i) { bool r = x[std::size_t(i)] % 16 == 13; for (int j = 1; j < 13; ++j) r &= x[std::size_t(i + j)] == x[std::size_t(i + j - 1)] - 1; ok &= !r; }  // a complete run leaves at once, so legal play never buries one
                    s.columns.emplace_back(); for (int v : x) s.columns.back().push_back(parseCard(std::string{"A23456789TJQK"[v % 16 - 1], "CDHS"[v / 16]})); s.hidden.push_back(p.down[c]); }
                if (!ok) { ++skipped; continue; }  // a finished run would already have left
                s.completed.assign(std::size_t(8 - q), 0); b->init(stock, none); b->load(s); std::vector<Move> line; Descend<> d(*b, line); const int e = int(d.empties().size()), inv = d.inversions(); bool good = stacked || d.ready();
                try { if (stacked) { if (general) { Packed keep; b->save(keep); if (!d.settleGaps()) { ++skipped; continue; } std::vector<Move> other; b->load(keep); Descend<> old(*b, other); beyond += !old.settle(); } else if (!d.settle()) { ++skipped; continue; } ++applies[std::min(inv, 8)]; three += e >= 3 && inv > 0; } else if (good) d.sort(); } catch (const std::exception&) { good = false; }
                for (int k = 0; k < 14; ++k) removed[k] += d.removedAt[k]; inSwap += d.removedInSwap;
                for (auto m : line) good = good && p.move(m.from, m.to, m.n);
                if (!good || p.runs != q) { if (bad++ == 0) std::cout << "COUNTEREXAMPLE " << s.text() << std::endl; }
                ++byRuns[q]; gapped += gap; withHidden += hid > 0; long o = longest; while (o < long(line.size()) && !longest.compare_exchange_weak(o, long(line.size())));
            } });
        pool.clear(); long n = 0; for (auto& x : byRuns) n += x; std::cout << mode << ": runs removed at step (0 = while carrying):"; for (auto& v : removed) std::cout << ' ' << v; std::cout << "; during an exchange " << inSwap; if (general) std::cout << "; positions the simple corollary does not cover " << beyond; std::cout << std::endl; if (stacked) { std::cout << "condition fails (skipped) " << skipped << "; applies, by inversions:"; for (auto& v : applies) std::cout << ' ' << v; std::cout << "; with three or more empty columns and an inversion " << three << std::endl; } std::cout << "positions " << n << " with gaps " << gapped << " with face-down cards " << withHidden << " longest win " << longest << " failures " << bad << " | by runs left:"; for (int q = 1; q <= 8; ++q) std::cout << ' ' << byRuns[q]; std::cout << std::endl; return bad > 0;
    }
    std::vector<std::string> in; for (std::string l; std::getline(std::cin, l);) in.push_back(l); std::atomic<std::size_t> next{0}, bad{0}; std::mutex mu; std::vector<int> cards[6]; std::vector<std::jthread> pool;
    for (int k = 0; k < atoi(a[2]); ++k) pool.emplace_back([&] { for (std::size_t i; (i = next++) < in.size();) {
        const auto x = in[i].find(' '), y = in[i].find(' ', x + 1); const auto deck = in[i].substr(x + 1, y - x - 1); const auto p = initialPosition(parseDeck(deck)); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p);
        int at[6] = {-1, -1, -1, -1, -1, -1}; std::vector<Move> played; Undo u;
        for (Move m : parseMoves(in[i].substr(y + 1))) {
            b->make(m, u); played.push_back(m); if (b->dealsLeft() || b->done == 8) continue;
            Packed s; b->save(s); int n = 0; for (int c = 0; c < 10; ++c) n += b->len[c];
            for (int w = 0; w < 6; ++w) if (at[w] < 0) {
                std::vector<Move> more; Finisher o(*b, more); Descend<> d(*b, more); bool ok = w == 0 ? o.ready() : w == 1 ? d.ready() : w == 2 ? o.finish() : w == 3 ? d.finish() : w == 4 ? d.settle() : d.settleGaps();
                if (ok && w == 1) d.sort();
                if (ok) { at[w] = n; if (w != 0 && w != 2) { auto all = played; all.insert(all.end(), more.begin(), more.end()); if (!verifySolution(deck, movesText(all)).ok) ++bad; } }
                b->load(s);
            }
        }
        std::lock_guard g(mu); for (int w = 0; w < 6; ++w) if (at[w] >= 0) cards[w].push_back(at[w]);
    } });
    pool.clear(); const char* name[] = {"chain theorem (H5)", "descending theorem", "old greedy finisher", "new greedy finisher", "corollary with inversions", "generalised corollary"};
    for (int w = 0; w < 6; ++w) { auto& c = cards[w]; std::sort(c.begin(), c.end()); std::cout << name[w] << ": lines " << c.size() << '/' << in.size(); if (!c.empty()) std::cout << ", cards left at first success, 10/50/90%: " << c[c.size() / 10] << ' ' << c[c.size() / 2] << ' ' << c[c.size() * 9 / 10]; std::cout << '\n'; }
    std::cout << "invalid completed lines " << bad << std::endl; (void)argc;
}
