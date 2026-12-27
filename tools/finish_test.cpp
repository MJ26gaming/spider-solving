// finish_test theorem COUNT SEED: random positions made of chains with at least one empty column; the construction must win every one, checked by the reference engine.
// finish_test lines < "id deck<TAB>solution": where on known winning lines the finisher takes over; prints "id moves total cards_left runs_done hidden_left moves_after_last_row" for the first success after the last stock row.
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include "spider/deal.hpp"
#include "spider/finish.hpp"
#include "spider/reference.hpp"
#include "spider/verifier.hpp"
using namespace spider;
static const EvalTables none = expandWeights(Weights{});
int main(int, char** a) {
    const std::string mode = a[1];
    if (mode == "theorem") {
        std::mt19937_64 rng(std::uint64_t(atoll(a[3]))); long ok = 0; std::map<int, long> byChains;
        for (long i = 0; i < atol(a[2]); ++i) {
            // q runs still to do, cut into chains: take for each of q columns-to-be the ranks K..A, any suits, and cut at random places, keeping at most 9 pieces
            const int q = 1 + int(rng() % 8); std::vector<std::vector<Card>> chain; std::vector<int> suits; for (int j = 0; j < q; ++j) suits.push_back(int(rng() % 4)); 
            { int n[4] = {}; bool bad = false; for (int s : suits) bad |= ++n[s] > 2; if (bad) { --i; continue; } }
            std::vector<std::vector<Card>> full(static_cast<std::size_t>(q)); for (int r = 13; r >= 1; --r) { std::shuffle(suits.begin(), suits.end(), rng); for (int j = 0; j < q; ++j) full[std::size_t(j)].push_back(makeCard(suits[std::size_t(j)], r)); }
            int cuts = int(rng() % std::uint64_t(10 - q)); std::vector<std::vector<Card>> col = full;
            while (cuts-- > 0) { auto& c = col[rng() % col.size()]; if (c.size() < 2) continue; const auto at = 1 + rng() % (c.size() - 1); std::vector<Card> t(c.begin() + long(at), c.end()); c.resize(at); col.push_back(t); }
            const int n = int(col.size()); while (col.size() < 10) col.emplace_back(); std::shuffle(col.begin(), col.end(), rng);
            Position p; p.columns = col; for (auto& c : col) p.hidden.push_back(c.empty() ? 0 : int(rng() % c.size()));  // face-down cards may remain below
            for (int s = 0; s < 4; ++s) { int have = 0; for (int x : suits) have += x == s; for (; have < 2; ++have) p.completed.push_back(s); }
            // a column that is a finished run cannot occur in play
            bool fin = false; for (auto& c : col) if (c.size() == 13) { bool same = true; for (Card k : c) same &= suitOf(k) == suitOf(c[0]); fin |= same; } if (fin) { --i; continue; }
            for (int c = 0; c < 10; ++c) if (p.hidden[std::size_t(c)]) p.hidden[std::size_t(c)] = 0;  // theorem as stated: all face up
            Board<> b; b.init(p.stock, none); b.load(p); std::vector<Move> m; Finisher f(b, m);
            if (!f.ready()) { std::cout << "not ready\n"; return 1; }
            f.sortChains(); ReferenceGame g(p, {13, 8}); for (Move x : m) g.apply(x);
            if (!g.won()) { std::cout << "FAILED " << p.text() << '\n'; return 1; }
            ++ok; ++byChains[n];
        }
        std::cout << "theorem: " << ok << " positions, all won by the construction; by number of chains:"; for (auto& [n, c] : byChains) std::cout << ' ' << n << ':' << c; std::cout << '\n';
        return 0;
    }
    for (std::string l; std::getline(std::cin, l);) {
        const auto tab = l.find('\t'); std::istringstream h(l.substr(0, tab)); std::string id, d; h >> id >> d; const auto line = parseMoves(l.substr(tab + 1));
        const auto p = initialPosition(parseDeck(d)); auto b = std::make_unique<Board<>>(); b->init(p.stock, none); b->load(p); Undo u; int i = 0, dealt = -1; bool hit = false;
        for (; i <= int(line.size()); ++i) {
            if (!b->dealsLeft()) {
                if (dealt < 0) dealt = i;
                auto c = std::make_unique<Board<>>(*b); std::vector<Move> m; Finisher f(*c, m);
                if (f.finish()) {
                    std::vector<Move> all(line.begin(), line.begin() + i); all.insert(all.end(), m.begin(), m.end());
                    if (!verifySolution(d, movesText(all)).ok) { const auto v = verifySolution(d, movesText(all)); std::cout << "INVALID " << id << ' ' << v.error << " at " << v.moves << " prefix " << i << "\n" << b->position().text() << '\n' << movesText(m) << '\n'; return 1; }
                    int cards = 0, hid = 0; for (int k = 0; k < 10; ++k) cards += b->len[k], hid += b->hidden[k];
                    std::cout << "" << id << ' ' << i << ' ' << line.size() << ' ' << cards << ' ' << int(b->done) << ' ' << hid << ' ' << i - dealt << '\n'; hit = true; break;
                }
            }
            if (i < int(line.size())) b->make(line[std::size_t(i)], u);
        }
        if (!hit) std::cout << id << " never\n";
    }
}
