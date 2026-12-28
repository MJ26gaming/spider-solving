// mistakes THREADS LIST BEAM [EVERY=1] < "id deck moves": decisive mistakes along winning lines. Every position of a complete win can be won. Each other legal move from it is tested:
//   LOST  the position after it is lost: condemned by the support rule ("rule"), or all legal play from it was listed, at most LIST positions, without a win ("closed:n")
//   WON   the position after it can be won: it lies on the stored win ("line"), the listing meets a won position ("listing"), or a beam of width BEAM wins ("beam"); BEAM 0: no beam
//         or the move can be undone at once ("undo"): a run without a completed suit that leaves an empty column or a card of the next rank, face up, may go back. Then the old position is reachable from the new one, so the new one can be won as well.
//   OPEN  neither shown. A failed search proves nothing.
// So a LOST row is a pair of positions, one legal move apart, the first with a verified win and the second with a proof of loss.
// Output, tab separated: id, index of the position, move, verdict, how, is it the move of the line, features of the move (header line), moves up to the position. Won continuations of the second position are not written: the first one's is the line itself.
#include <atomic>
#include <bit>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/support_memo.hpp"
#include "spider/verifier.hpp"
using namespace spider;
using B = Board<>;
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
static std::string key(const Packed& p) { std::size_t n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(22 + n, 0); s[0] = char(p.dealt); s[1] = char(p.done); for (std::size_t c = 0; c < 10; ++c) { s[2 + c] = char(p.len[c]); s[12 + c] = char(p.hidden[c]); } std::memcpy(s.data() + 22, p.cards, n); return s; }
static Packed unkey(const std::string& s) { Packed p; std::memset(&p, 0, sizeof p); p.dealt = std::uint8_t(s[0]); p.done = std::uint8_t(s[1]); for (std::size_t c = 0; c < 10; ++c) { p.len[c] = std::uint8_t(s[2 + c]); p.hidden[c] = std::uint8_t(s[12 + c]); } std::memcpy(p.cards, s.data() + 22, s.size() - 22); return p; }
struct Worker {
    const EvalTables w = expandWeights(defaultWeights()); std::unique_ptr<B> b = std::make_unique<B>(), q = std::make_unique<B>(); SupportMemo<10, 13> memo{1u << 20}; const int kings[4] = {2, 2, 2, 2}; std::unordered_map<std::string, std::pair<char, std::string>, Hash> known;
    std::string now(const B& x) const { Packed k; x.saveCanonical(k); return key(k); }
    std::vector<Move> legal(B& x) { Move m[B::kMaxMoves + 1]; const int n = x.moves(m, true); std::vector<Move> v(m, m + n); if (x.canDeal()) v.push_back(Move::deal()); return v; }
    std::pair<char, std::string> judge(const std::string& root, std::size_t limit) {
        if (auto f = known.find(root); f != known.end()) return f->second; q->load(unkey(root)); if (q->done == 8) return {'W', "line"}; if (memo(*q, 3000, kings) == Fate::LOST) return known[root] = {'L', "rule"};
        std::unordered_set<std::string, Hash> seen{root}; std::vector<const std::string*> todo{&*seen.begin()};
        while (!todo.empty()) { q->load(unkey(*todo.back())); todo.pop_back(); for (Move m : legal(*q)) { Undo v; q->make(m, v); auto x = now(*q); const auto f = known.find(x); if (q->done == 8 || (f != known.end() && f->second.first == 'W')) return {'W', "listing"};
                if (f == known.end() && !seen.contains(x) && memo(*q, 100, kings) != Fate::LOST) todo.push_back(&*seen.insert(std::move(x)).first); q->unmake(v); }
            if (seen.size() > limit) return {'O', "-"}; }
        const std::string how = "closed:" + std::to_string(seen.size()); for (auto& k : seen) known[k] = {'L', how}; return {'L', how}; }
    std::string run(const std::string& id, const std::string& deck, const std::string& text, std::size_t limit, int beam, int every) {
        known.clear(); std::ostringstream out; const auto p = initialPosition(parseDeck(deck)); b->init(p.stock, w); q->init(p.stock, w); if (!verifySolution(deck, text).ok) return "BAD " + id + '\n'; const auto line = parseMoves(text); Undo u; b->load(p); known[now(*b)] = {'W', "line"}; for (Move m : line) { b->make(m, u); known[now(*b)] = {'W', "line"}; }
        b->load(p); std::string pre;
        for (std::size_t i = 0; i < line.size(); ++i) { if (i % std::size_t(every) == 0) { const auto ms = legal(*b); int empty = 0, down = 0; for (int c = 0; c < 10; ++c) empty += !b->len[c], down += b->hidden[c];
                for (Move m : ms) { std::ostringstream f; const bool deal = m.isDeal(); int same = 0, mixed = 0, toEmpty = 0, empties = 0, turns = 0, run = 0, splits = 0, cards = 0, rank = 0, covers = 0, under = 0, lifts = 0, undo = 0, left = 0;
                    if (!deal) { const Card low = b->card[m.from][b->len[m.from] - m.n]; cards = m.n; rank = rankOf(low); toEmpty = !b->len[m.to]; if (!toEmpty) { const Card t = b->card[m.to][b->len[m.to] - 1]; (suitOf(t) == suitOf(low) ? same : mixed) = 1;
                            // covers: the card covered was the only open card of its rank (support for the next lower rank)
                            int open = 0; for (int c = 0; c < 10; ++c) if (b->len[c] && rankOf(b->card[c][b->len[c] - 1]) == rankOf(t)) ++open; covers = open == 1; }
                        empties = b->len[m.from] == m.n; turns = b->hidden[m.from] > 0 && b->len[m.from] - m.n == b->hidden[m.from]; if (b->len[m.from] > m.n && b->len[m.from] - m.n > b->hidden[m.from]) { const Card v = b->card[m.from][b->len[m.from] - m.n - 1]; under = v == low + 1; splits = under; lifts = rankOf(v) != rank + 1; } run = b->completes(m); undo = !run && !turns && !lifts; left = b->len[m.from] > m.n ? int(rankOf(b->card[m.from][b->len[m.from] - m.n - 1])) : 0; }
                    b->make(m, u); auto x = now(*b); auto v = undo ? std::pair<char, std::string>{'W', "undo"} : judge(x, limit); if (undo) if (auto k = known.find(x); k != known.end() && k->second.first == 'L') throw std::logic_error("an undoable move proved losing"); const bool own = std::memcmp(&m, &line[i], sizeof(Move)) == 0;
                    if (undo) known.try_emplace(x, v);
                    if (v.first == 'O' && beam) { SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = beam; Limits lim; lim.seconds = 20; if (solve(b->position(), cfg, lim).status == Status::SOLVED) known[x] = v = {'W', "beam"}; } b->unmake(u);
                    out << id << '\t' << i << '\t' << movesText({m}) << '\t' << (v.first == 'L' ? "LOST" : v.first == 'W' ? "WON" : "OPEN") << '\t' << v.second << '\t' << own << '\t' << int(b->dealt) << '\t' << int(b->done) << '\t' << down << '\t' << empty << '\t' << ms.size() << '\t' << deal << '\t' << cards << '\t' << rank << '\t' << same << '\t' << mixed << '\t' << toEmpty << '\t' << empties << '\t' << turns << '\t' << run << '\t' << splits << '\t' << covers << '\t' << undo << '\t' << lifts << '\t' << left << '\t' << b->score() << '\t' << pre << '\n'; } }
            b->make(line[i], u); pre += (pre.empty() ? "" : " ") + movesText({line[i]}); }
        out << "DONE " << id << '\n'; return out.str(); }
};
int main(int ac, char** a) {
    std::vector<std::array<std::string, 3>> in; for (std::string s; std::getline(std::cin, s);) { std::istringstream i(s); std::array<std::string, 3> x; i >> x[0] >> x[1]; std::getline(i, x[2]); x[2].erase(0, x[2].find_first_not_of(' ')); in.push_back(x); }
    std::cout << "id\tat\tmove\tverdict\thow\ton_line\trows\truns\tface_down\tempty\tlegal\tdeal\tcards\trank\tsame_suit\tmixed\tto_empty\tempties_column\tturns_card\tcompletes_run\tsplits_suited\tcovers_only_open\tundoable\tlifts_dealt\tleaves_rank\tscore\tprefix\n";
    std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool; for (int t = 0; t < atoi(a[1]); ++t) pool.emplace_back([&] { Worker w; for (std::size_t i; (i = next++) < in.size();) { std::string r; try { r = w.run(in[i][0], in[i][1], in[i][2], std::size_t(atoll(a[2])), atoi(a[3]), ac > 4 ? atoi(a[4]) : 1); } catch (const std::exception& e) { r = "ERROR " + in[i][0] + ' ' + e.what() + '\n'; } std::lock_guard g(mu); std::cout << r << std::flush; } });
}
