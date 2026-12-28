// turning THREADS SECONDS [LEVELS=3] < "id label deck moves": where does a line of play turn from winnable into lost? Lines of one deal must follow each other; label W: a complete win.
// For the positions p0..pn of a line, "can be won" is monotone: if p_k can be won, so can every earlier position; if p_k is lost, so is every later one. A search that fails says NOTHING, at p_k or elsewhere.
// Kept for each line: lo = last position with a winning continuation in hand, hi = first position with a proof of loss.
//   won:  the position lies on a stored win, or a beam wins from it, or a complete listing meets a won position. The continuation is written out in legal moves.
//   lost: the support rule condemns it, or ALL legal play from it was listed and stays among positions that are not won (closed set, docs/backtracking.md).
// Moves that can be undone at once (docs/no_return.md, theorem 1): the positions before and after are both winnable or both lost, so a result at one holds at the other. Only an irreversible move can separate lo and hi.
// Subdivision: level 1..LEVELS with growing effort. On each level the untried position in the middle of the widest stretch of (lo, hi) is tried next, until every position of the gap has been tried or the gap is closed.
// SECONDS: limit per deal. Output: LINE id label number positions lo hi how-won how-lost irreversible-moves-between; WIN / LOSS rows with the moves up to the position (and the continuation).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_map>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/support_memo.hpp"
#include "spider/verifier.hpp"
using namespace spider;
using B = Board<>;
using Clock = std::chrono::steady_clock;
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
static std::string key(const Packed& p) { std::size_t n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(22 + n, 0); s[0] = char(p.dealt); s[1] = char(p.done); for (std::size_t c = 0; c < 10; ++c) { s[2 + c] = char(p.len[c]); s[12 + c] = char(p.hidden[c]); } std::memcpy(s.data() + 22, p.cards, n); return s; }
static Packed unkey(const std::string& s) { Packed p; std::memset(&p, 0, sizeof p); p.dealt = std::uint8_t(s[0]); p.done = std::uint8_t(s[1]); for (std::size_t c = 0; c < 10; ++c) { p.len[c] = std::uint8_t(s[2 + c]); p.hidden[c] = std::uint8_t(s[12 + c]); } std::memcpy(p.cards, s.data() + 22, s.size() - 22); return p; }
struct Known { bool won = false; std::string next, how; };  // won: key of the next position of a winning continuation (empty: already won)
struct Line { std::string label; std::vector<Move> moves; };
struct Worker {
    const EvalTables w = expandWeights(defaultWeights()); Position p; std::unique_ptr<B> b = std::make_unique<B>(), q = std::make_unique<B>(); SupportMemo<10, 13> memo{1u << 20}; const int kings[4] = {2, 2, 2, 2};
    std::unordered_map<std::string, Known, Hash> known; std::unordered_map<std::string, int, Hash> tried;  // tried: highest level without a result
    std::string deckText; Clock::time_point t0 = Clock::now();
    double el() const { return std::chrono::duration<double>(Clock::now() - t0).count(); }
    std::string now(const B& x) const { Packed k; x.saveCanonical(k); return key(k); }
    void won(const std::vector<std::string>& ks, const std::string& how) { for (std::size_t i = ks.size(); i-- > 0;) if (!known.contains(ks[i])) known[ks[i]] = {true, i + 1 < ks.size() ? ks[i + 1] : "", how}; }
    std::vector<Move> legal(B& x) { Move m[B::kMaxMoves + 1]; const int n = x.moves(m, true); std::vector<Move> v(m, m + n); if (x.canDeal()) v.push_back(Move::deal()); return v; }
    // Moves of the winning continuation from the real position x (columns may be arranged differently from the stored one after the last row)
    std::vector<Move> continuation(B& x) { std::vector<Move> out; Undo u; std::string k = now(x); while (x.done < 8) { const std::string want = known.at(k).next; bool f = false; for (Move m : legal(x)) { x.make(m, u); if (now(x) == want) { out.push_back(m); f = true; break; } x.unmake(u); } if (!f) throw std::logic_error("continuation broken"); k = want; } return out; }
    // Complete listing: 1 lost, 2 won, 0 cut short
    int list(const std::string& root, std::size_t limit, double until) {
        struct N { const std::string* k; std::int64_t up; }; std::vector<N> node; std::unordered_map<std::string, std::int64_t, Hash> seen; std::vector<std::int64_t> todo; auto r = seen.emplace(root, 0).first; node.push_back({&r->first, -1}); todo.push_back(0);
        while (!todo.empty()) { const auto at = todo.back(); todo.pop_back(); q->load(unkey(*node[std::size_t(at)].k));
            for (Move m : legal(*q)) { Undo v; q->make(m, v); auto x = now(*q); const bool full = q->done == 8; const auto f = known.find(x); const bool good = full || (f != known.end() && f->second.won);
                if (good) { std::vector<std::string> path; if (full) path.push_back(x); for (auto j = at; j >= 0; j = node[std::size_t(j)].up) path.insert(path.begin(), *node[std::size_t(j)].k); if (!full) path.push_back(x); won(path, "listing"); q->unmake(v); return 2; }
                if (!seen.contains(x) && f == known.end() && memo(*q, 100, kings) != Fate::LOST) { auto [it, ok] = seen.emplace(std::move(x), std::int64_t(node.size())); node.push_back({&it->first, at}); todo.push_back(std::int64_t(node.size()) - 1); }
                q->unmake(v); }
            if (seen.size() > limit || ((node.size() & 255) == 0 && el() > until)) return 0; }
        const std::string how = "closed:" + std::to_string(seen.size()); for (auto& [k, v] : seen) known[k] = {false, "", how}; return 1; }
    std::string run(const std::string& id, const std::string& deck, const std::vector<Line>& lines, double secs, int levels) {
        deckText = deck; p = initialPosition(parseDeck(deck)); b->init(p.stock, w); q->init(p.stock, w); std::ostringstream out; Undo u; t0 = Clock::now();
        std::vector<std::vector<std::string>> at(lines.size()); std::vector<std::vector<bool>> undo(lines.size());
        const auto spread = [&](std::size_t i) { const auto& x = at[i]; for (std::size_t k = 0; k + 1 < x.size(); ++k) if (undo[i][k]) if (auto f = known.find(x[k]); f != known.end() && !known.contains(x[k + 1])) { const Known v = f->second; known[x[k + 1]] = {v.won, v.won ? x[k] : "", v.how}; }
            for (std::size_t k = x.size() - 1; k-- > 0;) if (undo[i][k]) if (auto f = known.find(x[k + 1]); f != known.end() && !known.contains(x[k])) { const Known v = f->second; known[x[k]] = {v.won, v.won ? x[k + 1] : "", v.how}; } };
        for (std::size_t i = 0; i < lines.size(); ++i) { b->load(p); at[i].push_back(now(*b)); for (Move m : lines[i].moves) { bool back = false; if (!m.isDeal() && !b->completes(m)) { const int rest = b->len[m.from] - m.n; back = !rest || (rest > b->hidden[m.from] && rankOf(b->card[m.from][rest - 1]) == rankOf(b->card[m.from][rest]) + 1); } undo[i].push_back(back); b->make(m, u); at[i].push_back(now(*b)); } if (b->done == 8) won(at[i], "stored"); }
        const int width[] = {500, 4000, 32000}; const std::size_t cap[] = {20000, 300000, 3000000}; std::map<std::string, bool> said;
        for (int level = 0; level <= levels; ++level) for (std::size_t i = 0; i < lines.size(); ++i) { b->load(p); const auto& x = at[i]; const int n = int(x.size()); if (known.contains(x.back()) && known[x.back()].won) continue;  // a line whose end can be won did not fail
            const auto ends = [&] { spread(i); int lo = -1, hi = n; for (int k = 0; k < n; ++k) if (auto f = known.find(x[std::size_t(k)]); f != known.end()) { if (f->second.won) lo = k; else if (hi == n) hi = k; } return std::pair(lo, hi); };
            if (!level) { for (int k = 0; k < n; ++k) if (!known.contains(x[std::size_t(k)])) { q->load(unkey(x[std::size_t(k)])); if (memo(*q, 3000, kings) == Fate::LOST) { known[x[std::size_t(k)]] = {false, "", "rule"}; break; } } continue; }
            for (;;) { const auto [lo, hi] = ends(); if (hi == n || hi - lo <= 1 || el() > secs) break;  // without a proved loss there is no gap to close
                int best = -1, from = lo, size = 0; for (int k = lo + 1; k <= hi; ++k) if (k == hi || (tried.contains(x[std::size_t(k)]) && tried[x[std::size_t(k)]] >= level)) { if (k - from - 1 > size) size = k - from - 1, best = (from + k) / 2; from = k; }
                if (best < 0) break; const auto& s = x[std::size_t(best)]; tried[s] = level;
                // a beam from the real position, then the listing
                b->load(p); for (int k = 0; k < best; ++k) b->make(lines[i].moves[std::size_t(k)], u);
                SolverConfig cfg; cfg.algorithm = "beam"; cfg.beam.width = width[level - 1]; Limits lim; lim.seconds = std::max(0.1, secs - el()); const auto r = solve(b->position(), cfg, lim);
                if (r.status == Status::SOLVED) { std::vector<std::string> ks{now(*b)}; for (Move m : r.solution) { b->make(m, u); ks.push_back(now(*b)); } won(ks, "beam" + std::to_string(width[level - 1])); continue; }
                list(s, cap[level - 1], secs); } }
        for (std::size_t i = 0; i < lines.size(); ++i) { spread(i); const auto& x = at[i]; const int n = int(x.size()); int lo = -1, hi = n; for (int k = 0; k < n; ++k) if (auto f = known.find(x[std::size_t(k)]); f != known.end()) { if (f->second.won) lo = k; else if (hi == n) hi = k; } if (lo == n - 1) continue; if (lo > hi) throw std::logic_error("contradiction " + id);
            const std::string all = movesText(lines[i].moves); const auto pre = [&](int k) { return movesText({lines[i].moves.begin(), lines[i].moves.begin() + k}); };
            out << "LINE " << id << ' ' << lines[i].label << ' ' << i << ' ' << n << ' ' << lo << ' ' << (hi < n ? std::to_string(hi) : "-") << ' ' << (lo >= 0 ? known[x[std::size_t(lo)]].how : "-") << ' ' << (hi < n ? known[x[std::size_t(hi)]].how : "-") << ' ' << [&] { int c = 0; for (int k = std::max(lo, 0); k < std::min(hi, n - 1); ++k) c += !undo[i][std::size_t(k)]; return c; }() << '\n';
            if (hi == n || lo < 0) continue; const std::string tag = x[std::size_t(lo)] + x[std::size_t(hi)]; if (said[tag]) continue; said[tag] = true;
            b->load(p); for (int k = 0; k < lo; ++k) b->make(lines[i].moves[std::size_t(k)], u); const auto c = continuation(*b); if (!verifySolution(deck, pre(lo) + ' ' + movesText(c)).ok) throw std::logic_error("win does not replay " + id);
            out << "WIN " << id << ' ' << i << ' ' << lo << " | " << pre(lo) << " | " << movesText(c) << "\nLOSS " << id << ' ' << i << ' ' << hi << " | " << pre(hi) << '\n'; }
        out << "DONE " << id << " s=" << el() << '\n'; return out.str(); }
};
int main(int ac, char** a) {
    std::vector<std::pair<std::string, std::string>> deals; std::map<std::string, std::vector<Line>> lines; const int levels = ac > 3 ? atoi(a[3]) : 3;
    for (std::string s; std::getline(std::cin, s);) { std::istringstream in(s); std::string id, lab, deck, mv; in >> id >> lab >> deck; std::getline(in, mv); if (!lines.contains(id)) deals.emplace_back(id, deck); lines[id].push_back({lab, parseMoves(mv)}); }
    std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < atoi(a[1]); ++t) pool.emplace_back([&] { for (std::size_t i; (i = next++) < deals.size();) { std::string r; try { Worker w; r = w.run(deals[i].first, deals[i].second, lines[deals[i].first], atof(a[2]), levels); } catch (const std::exception& e) { r = "ERROR " + deals[i].first + ' ' + e.what() + '\n'; } std::lock_guard g(mu); std::cout << r << std::flush; } });
}
