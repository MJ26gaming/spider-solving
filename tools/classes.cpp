// classes MAXCONF THREADS EVERY < "id deck moves": components and classes. For positions along the lines, the class is the set of ALL legal-looking arrangements with the same frozen cards:
//   anchor  the first card of a column that lies on a face-down card or on a dealt contact (docs/no_return.md, theorem 4); frozen: the anchor and everything under it. In a column with neither, nothing is frozen and its bottom card stands on a floor.
//   movable every other card; it lies on a card of the next rank, or on a floor. No completed run is left on the table.
// Every component lies inside one class. The class is listed by placing the movable cards rank by rank; the components in it are then found with undoable moves.
// Prints id, index, rows dealt, movable cards, floors, arrangements in the class, components, size of the component of the line, and for that component: exits = different positions one irreversible move away (stock row not counted), exit classes, exit components (- if a class is over MAXCONF), stock-row exits.
// Self-checks: undoable moves stay in the class; the component of the line is in the list; lifts from one column lead to one class.
#include <algorithm>
#include <atomic>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
using namespace spider;
using B = Board<>;
using Str = std::string;
static Str key(const Packed& p) { std::size_t n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; Str s(22 + n, 0); s[0] = char(p.dealt); s[1] = char(p.done); for (std::size_t c = 0; c < 10; ++c) { s[2 + c] = char(p.len[c]); s[12 + c] = char(p.hidden[c]); } std::memcpy(s.data() + 22, p.cards, n); return s; }
static Packed unkey(const Str& s) { Packed p; std::memset(&p, 0, sizeof p); p.dealt = std::uint8_t(s[0]); p.done = std::uint8_t(s[1]); for (std::size_t c = 0; c < 10; ++c) { p.len[c] = std::uint8_t(s[2 + c]); p.hidden[c] = std::uint8_t(s[12 + c]); } std::memcpy(p.cards, s.data() + 22, s.size() - 22); return p; }
static int frozen(const B& b, int c) { int f = b.hidden[c] ? b.hidden[c] + 1 : 0; for (int i = std::max<int>(1, b.hidden[c] + 1); i < b.len[c]; ++i) if (rankOf(b.card[c][i - 1]) != rankOf(b.card[c][i]) + 1) f = i + 1; return f; }  // number of frozen cards, the anchor included
static bool undoable(const B& b, Move x) { if (x.isDeal() || b.completes(x)) return false; const int rest = b.len[x.from] - x.n; return !rest || (rest > b.hidden[x.from] && rankOf(b.card[x.from][rest - 1]) == rankOf(b.card[x.from][rest]) + 1); }
struct Class { bool cut = false; std::unordered_map<Str, int> part; std::vector<int> size; };
struct Worker {
    std::unique_ptr<B> b = std::make_unique<B>(), q = std::make_unique<B>(); std::size_t maxConf; std::map<Str, std::shared_ptr<Class>> memo; EvalTables none = expandWeights(Weights{});
    Str now(const B& x) const { Packed k; x.saveCanonical(k); return key(k); }
    Str name(const B& x) const { std::vector<Str> col; int cnt[64] = {}; for (int c = 0; c < 10; ++c) { const int f = frozen(x, c); Str s(1, char(x.hidden[c])); for (int i = 0; i < f; ++i) s.push_back(char(x.card[c][i])); for (int i = f; i < x.len[c]; ++i) ++cnt[x.card[c][i] & 63]; col.push_back(s); } if (!x.canDeal() && x.dealt == 5) std::sort(col.begin(), col.end()); Str n(1, char(x.dealt)); for (auto& s : col) n += s + char(127); for (int i = 0; i < 64; ++i) n.push_back(char(cnt[i])); return n; }
    std::shared_ptr<Class> list(const B& x) {
        const Str id = name(x); if (auto f = memo.find(id); f != memo.end()) return f->second; auto out = std::make_shared<Class>(); if (memo.size() > 400) memo.clear(); memo[id] = out;
        // places: columns as growing vectors; movable cards by rank from the king down
        std::vector<Card> col[10]; int hid[10]; std::vector<Card> mv[14]; Packed base; x.save(base); for (int c = 0; c < 10; ++c) { hid[c] = x.hidden[c]; const int f = frozen(x, c); col[c].assign(x.card[c], x.card[c] + f); for (int i = f; i < x.len[c]; ++i) mv[rankOf(x.card[c][i])].push_back(x.card[c][i]); } for (auto& v : mv) std::sort(v.begin(), v.end());
        const bool sorted = x.dealt == 5; std::vector<const Str*> order;
        const std::function<void(int, std::size_t)> place = [&](int r, std::size_t k) {
            if (out->cut) return;
            if (r == 0) { Packed p = base; int at = 0; for (int c = 0; c < 10; ++c) { p.len[c] = decltype(p.len[c] + 0)(col[c].size()); p.hidden[c] = decltype(p.hidden[c] + 0)(hid[c]); for (Card y : col[c]) p.cards[at++] = y; }
                for (int c = 0; c < 10; ++c) if (int n = int(col[c].size()); n - hid[c] >= 13) { bool run = true; for (int j = 1; j < 13; ++j) run &= col[c][std::size_t(n - j - 1)] == col[c][std::size_t(n - j)] + 1; if (run && rankOf(col[c].back()) == 1) return; }
                q->load(p); auto [it, f] = out->part.emplace(now(*q), -1); if (f) order.push_back(&it->first); if (out->part.size() > maxConf) out->cut = true; return; }
            if (k == mv[r].size()) { place(r - 1, 0); return; }
            const Card z = mv[r][k]; bool floorUsed = false;
            for (int c = 0; c < 10; ++c) { if (col[c].empty()) { if (sorted && floorUsed) continue; floorUsed = true; } else if (int(col[c].size()) == hid[c] || rankOf(col[c].back()) != r + 1) continue; col[c].push_back(z); place(r, k + 1); col[c].pop_back(); } };
        place(13, 0); if (out->cut) { out->part.clear(); return out; }
        Move ms[B::kMaxMoves + 1]; Undo u;
        for (const Str* s : order) { if (out->part[*s] >= 0) continue; const int id2 = int(out->size.size()); int n = 0; std::vector<Str> todo{*s}; out->part[*s] = id2;
            while (!todo.empty()) { const Str t = todo.back(); todo.pop_back(); ++n; b->load(unkey(t)); const int m = b->moves(ms, true); for (int j = 0; j < m; ++j) if (undoable(*b, ms[j])) { b->make(ms[j], u); auto f = out->part.find(now(*b)); if (f == out->part.end()) throw std::logic_error("an undoable move left the class"); if (f->second < 0) { f->second = id2; todo.push_back(f->first); } b->unmake(u); } }
            out->size.push_back(n); }
        return out; }
    Str run(const Str& id, const Str& deck, const Str& text, int every) { memo.clear(); std::ostringstream o; const auto p0 = initialPosition(parseDeck(deck)); b->init(p0.stock, none); q->init(p0.stock, none); auto at = std::make_unique<B>(); at->init(p0.stock, none); at->load(p0); Undo u; int i = 0; const auto line = parseMoves(text);
        for (Move m : line) { if (i++ % every == 0) { const auto C = list(*at); int mov = 0, fl = 0; for (int c = 0; c < 10; ++c) { const int f = frozen(*at, c); mov += at->len[c] - f; fl += !f; } o << id << '\t' << i - 1 << '\t' << int(at->dealt) << '\t' << mov << '\t' << fl << '\t';
                if (C->cut) o << '>' << maxConf << "\t-\t-\t-\t-\t-\t-\n"; else { const auto me = C->part.find(now(*at)); if (me == C->part.end()) throw std::logic_error("position not in its class");
                    std::set<Str> exits, classes; std::set<std::pair<Str, int>> parts; std::map<int, std::set<Str>> lift; bool known = true; std::size_t rows = 0; const int mine = me->second; std::vector<Str> all; for (auto& [k, v] : C->part) if (v == mine) all.push_back(k); auto x = std::make_unique<B>(); x->init(p0.stock, none); Move ms[B::kMaxMoves + 1]; Undo v;
                    for (auto& k : all) { x->load(unkey(k)); rows += x->canDeal(); const int n = x->moves(ms, true); for (int j = 0; j < n; ++j) if (!undoable(*x, ms[j])) { const bool full = x->completes(ms[j]); const int f = ms[j].from; x->make(ms[j], v); const Str e = now(*x); if (exits.insert(e).second) { const Str c = name(*x); classes.insert(c); if (x->dealt < 5 && !full) lift[f].insert(c); if (known) { if (x->done == 8) parts.insert({c, 0}); else { const auto D = list(*x); if (D->cut) known = false; else parts.insert({c, D->part.at(e)}); } } } x->unmake(v); } }
                    for (auto& [f, s] : lift) if (s.size() > 1) throw std::logic_error("lifts from one column lead to several classes");
                    o << C->part.size() << '\t' << C->size.size() << '\t' << all.size() << '\t' << exits.size() << '\t' << classes.size() << '\t' << (known ? std::to_string(parts.size()) : "-") << '\t' << rows << '\n'; } }
            at->make(m, u); }
        return o.str(); }
};
int main(int, char** a) { std::vector<std::array<Str, 3>> in; for (Str l; std::getline(std::cin, l);) { std::istringstream s(l); std::array<Str, 3> x; s >> x[0] >> x[1]; std::getline(s, x[2]); in.push_back(x); } std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < atoi(a[2]); ++t) pool.emplace_back([&] { Worker w; w.maxConf = std::size_t(atoll(a[1])); for (std::size_t i; (i = next++) < in.size();) { Str r; try { r = w.run(in[i][0], in[i][1], in[i][2], atoi(a[3])); } catch (const std::exception& e) { r = "ERROR " + in[i][0] + ' ' + e.what() + '\n'; } std::lock_guard g(mu); std::cout << r << std::flush; } }); }
