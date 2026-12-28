// components CAP THREADS < "id deck moves": strongly connected components of the positions (docs/no_return.md, theorem 4). A component is what undoable moves connect; every other move leaves it for good.
// With a file of positions: components CAP THREADS FILE.cert [SAMPLE], as written by tools/firstevent. Positions in canonical form.
// Prints id, index, rows dealt, face-down cards, dealt contacts, size of the component (">CAP" if cut), exits (different positions one irreversible move away), of these condemned by the support rule.
// Self-check: every undoable move must keep, every other move must lower, (rows left, cards in play, face-down cards, dealt contacts) in lexicographic order.
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <thread>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/support_memo.hpp"
using namespace spider;
using B = Board<>;
static std::string key(const Packed& p) { std::size_t n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(22 + n, 0); s[0] = char(p.dealt); s[1] = char(p.done); for (std::size_t c = 0; c < 10; ++c) { s[2 + c] = char(p.len[c]); s[12 + c] = char(p.hidden[c]); } std::memcpy(s.data() + 22, p.cards, n); return s; }
static Packed unkey(const std::string& s) { Packed p; std::memset(&p, 0, sizeof p); p.dealt = std::uint8_t(s[0]); p.done = std::uint8_t(s[1]); for (std::size_t c = 0; c < 10; ++c) { p.len[c] = std::uint8_t(s[2 + c]); p.hidden[c] = std::uint8_t(s[12 + c]); } std::memcpy(p.cards, s.data() + 22, s.size() - 22); return p; }
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
static std::array<int, 4> level(const B& b) { std::array<int, 4> v{5 - b.dealt, 0, 0, 0}; for (int c = 0; c < 10; ++c) { v[1] += b.len[c]; v[2] += b.hidden[c]; for (int i = std::max<int>(1, b.hidden[c]); i < b.len[c]; ++i) v[3] += rankOf(b.card[c][i - 1]) != rankOf(b.card[c][i]) + 1; } return v; }
int main(int ac, char** a) {
    struct Job { std::string id, deck, moves; std::vector<std::string> pos; }; std::vector<Job> jobs; const std::size_t cap = std::size_t(atoll(a[1]));
    if (ac > 3) { std::ifstream f(a[3]); std::string w, deck, l; f >> w >> deck; std::getline(f, l); std::getline(f, l); std::istringstream h(l); int stage; h >> w >> stage; std::vector<std::string> all; while (std::getline(f, l)) all.push_back(l); std::mt19937_64 g(1); std::shuffle(all.begin(), all.end(), g); all.resize(std::min(all.size(), std::size_t(ac > 4 ? atoi(a[4]) : 200)));
        for (auto& x : all) { Packed p; std::memset(&p, 0, sizeof p); p.dealt = std::uint8_t(stage); int c = 0, n = 0; std::istringstream in(x); for (std::string col; std::getline(in, col, '/'); ++c) { const auto bar = col.find('|'); p.hidden[c] = std::uint8_t(std::stoi(col.substr(0, bar))); p.len[c] = std::uint8_t((col.size() - bar - 1) / 2); for (std::size_t k = bar + 1; k + 1 < col.size(); k += 2) p.cards[n++] = parseCard(col.substr(k, 2)); }
            p.done = std::uint8_t((54 + 10 * stage - n) / 13); jobs.push_back({a[3], deck, "", {key(p)}}); }
    } else for (std::string l; std::getline(std::cin, l);) { std::istringstream in(l); Job j; in >> j.id >> j.deck; std::getline(in, j.moves); jobs.push_back(j); }
    static const EvalTables none = expandWeights(Weights{}); std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool; std::atomic<int> bad{0};
    for (int t = 0; t < atoi(a[2]); ++t) pool.emplace_back([&] { const int kings[4] = {2, 2, 2, 2}; for (std::size_t i; (i = next++) < jobs.size();) { Job& j = jobs[i]; const auto p0 = initialPosition(parseDeck(j.deck)); auto b = std::make_unique<B>(), q = std::make_unique<B>(); b->init(p0.stock, none); q->init(p0.stock, none); SupportMemo<10, 13> memo(1u << 18); Undo u; std::ostringstream o;
        if (j.pos.empty()) { b->load(p0); Packed k; b->saveCanonical(k); j.pos.push_back(key(k)); for (Move m : parseMoves(j.moves)) { b->make(m, u); b->saveCanonical(k); j.pos.push_back(key(k)); } }
        std::unordered_set<std::string, Hash> old; std::string was;
        for (std::size_t n = 0; n < j.pos.size(); ++n) { if (old.contains(j.pos[n])) continue; old.clear(); std::unordered_set<std::string, Hash> exits; std::vector<const std::string*> todo{&*old.insert(j.pos[n]).first}; b->load(unkey(j.pos[n])); const auto lv = level(*b); if (b->done == 8) break; Move mv[B::kMaxMoves + 1]; bool cut = false;
            while (!todo.empty() && !cut) { q->load(unkey(*todo.back())); todo.pop_back(); int m = q->moves(mv, true); if (q->canDeal()) mv[m++] = Move::deal();
                for (int k = 0; k < m; ++k) { const Move x = mv[k]; const int rest = x.isDeal() ? 0 : q->len[x.from] - x.n; const bool can = !x.isDeal() && !q->completes(x) && (!rest || (rest > q->hidden[x.from] && rankOf(q->card[x.from][rest - 1]) == rankOf(q->card[x.from][rest]) + 1));
                    q->make(x, u); const auto v = level(*q); if (can ? v != lv : !(v < lv)) ++bad; Packed w; q->saveCanonical(w); auto s = key(w); if (can) { if (auto [it, f] = old.insert(std::move(s)); f) todo.push_back(&*it); } else exits.insert(std::move(s)); q->unmake(u); }
                cut = old.size() > cap; }
            std::size_t lost = 0, tested = 0; if (!cut && exits.size() <= 3000) for (auto& s : exits) { q->load(unkey(s)); ++tested; lost += q->done != 8 && memo(*q, 3000, kings) == Fate::LOST; }
            o << j.id << '\t' << n << '\t' << 5 - lv[0] << '\t' << lv[2] << '\t' << lv[3] << '\t' << (cut ? ">" : "") << (cut ? cap : old.size()) << '\t' << exits.size() << '\t' << (tested ? std::to_string(lost) : "-") << '\n'; }
        std::lock_guard g(mu); std::cout << o.str() << std::flush; } });
    pool.clear(); if (bad) { std::cerr << bad << " MOVES AGAINST THE THEOREM\n"; return 1; }
}
