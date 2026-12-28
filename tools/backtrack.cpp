// backtrack BUDGET LIMIT THREADS OUTDIR [INNER=BUDGET] < "id label deck moves": proof-guided backtracking along stored lines of play. Lines of one deal must follow each other.
//  1. Every position of a line is tested with the support rule and the order rule (support_memo.hpp, BUDGET abstract states). A condemned position cannot be won, so neither can any later one.
//  2. From the last position not condemned, going back: ALL legal play from the position is listed, with full positions compared byte by byte. Condemned positions and positions proved lost before are not followed.
//     If the listing ends within LIMIT positions without a win, the set is closed: every legal move from it stays in it or enters a lost position. No play from it can win, cycles included, so ALL its positions are lost.
//     Inside a listing the rule has a limit of INNER abstract states; a position over the limit is simply followed. Alternatives (step 3) are tested with 5 INNER.
//     They are remembered, and the position before is tried. A listing that is cut short proves nothing.
//  3. The first position where this fails is the decision point: the last position of the line not known to be lost. Its legal successors, and those of all earlier positions, that are not known to be lost and are not on a line are written to OUTDIR/ID.next, nearest first.
// Verdicts are about POSITIONS. The deal itself is lost only if its first position is (printed as DEAL-LOST).
#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/support_memo.hpp"
using namespace spider;
using B = Board<>;
struct Hash { std::size_t operator()(const std::string& s) const { return std::hash<std::string_view>{}(s); } };
static std::string key(const Packed& p) { int n = 0; for (int c = 0; c < 10; ++c) n += p.len[c]; std::string s(std::size_t(21 + n), 0); s[0] = char(p.dealt); for (int c = 0; c < 10; ++c) { s[std::size_t(1 + c)] = char(p.len[c]); s[std::size_t(11 + c)] = char(p.hidden[c]); } std::memcpy(s.data() + 21, p.cards, std::size_t(n)); return s; }
static Packed unkey(const std::string& s) { Packed p; std::memset(&p, 0, sizeof p); p.dealt = std::uint8_t(s[0]); for (int c = 0; c < 10; ++c) { p.len[c] = std::uint8_t(s[std::size_t(1 + c)]); p.hidden[c] = std::uint8_t(s[std::size_t(11 + c)]); } std::memcpy(p.cards, s.data() + 21, s.size() - 21); p.done = std::uint8_t((54 + 10 * p.dealt - int(s.size() - 21)) / 13); return p; }
using Set = std::unordered_set<std::string, Hash>;
struct Line { std::string label, text; };
static std::string work(const std::string& id, const std::string& deck, const std::vector<Line>& lines, long budget, std::size_t limit, const std::string& dir, long inner) {
    static const EvalTables none = expandWeights(Weights{}); const int kings[4] = {2, 2, 2, 2};
    const auto p = initialPosition(parseDeck(deck)); SupportMemo<10, 13> memo(2u << 20); auto b = std::make_unique<B>(); b->init(p.stock, none); Undo u; Move mv[B::kMaxMoves + 1]; std::ostringstream out;
    const auto t0 = std::chrono::steady_clock::now();
    Set lost;  // proved by a closed listing
    std::unordered_map<std::string, Fate, Hash> rule; const auto test = [&](const std::string& k) { if (auto it = rule.find(k); it != rule.end()) return it->second; b->load(unkey(k)); const Fate f = memo(*b, budget, kings); rule.emplace(k, f); return f; };
    std::unordered_map<std::string, std::size_t, Hash> open;  // listings cut short
    // 1 lost, 0 cut short, 2 a won position was met
    const auto close = [&](const std::string& root, std::size_t& size, std::size_t& cut) {
        Set seen; std::vector<const std::string*> todo; seen.insert(root); todo.push_back(&*seen.begin()); cut = 0; auto q = std::make_unique<B>(); q->init(p.stock, none);
        while (!todo.empty()) {
            const std::string& s = *todo.back(); todo.pop_back(); q->load(unkey(s)); if (q->done == 8) return 2;
            const auto step = [&](Move m) { Undo v; q->make(m, v); Packed w; q->saveCanonical(w); auto x = key(w); if (seen.contains(x)) {} else if (lost.contains(x) || memo(*q, inner, kings) == Fate::LOST) ++cut; else todo.push_back(&*seen.insert(std::move(x)).first); q->unmake(v); };
            Move all[B::kMaxMoves + 1]; const int n = q->moves(all, true); for (int i = 0; i < n; ++i) step(all[i]); if (q->canDeal()) step(Move::deal());
            size = seen.size(); if (size > limit) return 0;
        }
        size = seen.size(); lost.merge(seen); return 1; };
    struct At { std::string key; std::vector<Move> path; int back; }; std::vector<At> decisions; Set onLine;
    for (auto& l : lines) {
        const auto line = parseMoves(l.text); std::vector<std::string> at; b->load(p); Packed k; b->saveCanonical(k); at.push_back(key(k)); for (Move m : line) { b->make(m, u); b->saveCanonical(k); at.push_back(key(k)); }
        for (auto& x : at) onLine.insert(x);
        const int n = int(at.size()); int first = n; std::string marks; for (int i = 0; i < n; ++i) { const Fate f = test(at[std::size_t(i)]); marks += f == Fate::LOST ? 'X' : f == Fate::OPEN ? '.' : '?'; if (f == Fate::LOST && first == n) first = i; }
        int later = 0; for (int i = first; i < n; ++i) later += marks[std::size_t(i)] != 'X';  // lost because an earlier position is, though the rule does not see it
        int i = first - 1; std::size_t size = 0, cut = 0; int why = 1; std::ostringstream how;
        for (; i >= 0; --i) { const auto& x = at[std::size_t(i)]; if (lost.contains(x)) continue; if (open.contains(x)) { why = 0; size = open[x]; break; } why = close(x, size, cut); if (why == 1) how << ' ' << i << ':' << size; else { if (!why) open[x] = size; break; } }
        std::cerr << id << ' ' + l.label + " at " << i << " listed " << size << " t=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() << std::endl;
        out << id << ' ' << l.label << " positions " << n << " rule-lost-from " << (first < n ? std::to_string(first) : "-") << " later-unseen " << later << " lost-from " << (i + 1 < n ? std::to_string(i + 1) : "-") << " rows-dealt " << (i >= 0 ? int(at[std::size_t(i)][0]) : 0) << (why == 2 ? " WIN-MET" : "") << (i < 0 ? " DEAL-LOST" : "") << " closed" << how.str() << " | " << marks << '\n';
        for (int j = i; j >= 0; --j) decisions.push_back({at[std::size_t(j)], {line.begin(), line.begin() + j}, i - j});
    }
    std::stable_sort(decisions.begin(), decisions.end(), [](auto& x, auto& y) { return x.back < y.back; });
    Set did; std::size_t all = 0, dead = 0, on = 0, kept = 0; std::ofstream f(dir + "/" + id + ".next");
    for (auto& d : decisions) { if (!did.insert(d.key).second) continue;
        b->load(p); for (Move m : d.path) b->make(m, u); std::vector<Move> ms; { const int n = b->moves(mv, true); ms.assign(mv, mv + n); if (b->canDeal()) ms.push_back(Move::deal()); }
        for (Move m : ms) { b->make(m, u); Packed k; b->saveCanonical(k); auto x = key(k); b->unmake(u); ++all; if (onLine.contains(x)) { ++on; continue; }
            Packed keep; b->save(keep); const bool gone = lost.contains(x) || [&] { b->load(unkey(x)); return memo(*b, inner * 5, kings); }() == Fate::LOST; b->load(keep); if (gone) { ++dead; continue; } if (!did.insert("s" + x).second) continue; ++kept; auto path = d.path; path.push_back(m); std::string t = movesText(path); for (char& c : t) if (c == ' ') c = ','; f << id << "#b" << d.back << '_' << kept << ' ' << deck << ' ' << t << '\n'; } }
    out << id << " SUMMARY lines " << lines.size() << " decision-points " << did.size() - kept << " successors " << all << " lost " << dead << " on-a-line " << on << " new-starts " << kept << " positions-in-closed-sets " << lost.size() << '\n';
    return out.str();
}
int main(int ac, char** a) {
    std::vector<std::pair<std::string, std::string>> deals; std::map<std::string, std::vector<Line>> lines;
    for (std::string s; std::getline(std::cin, s);) { std::istringstream in(s); std::string id, lab, deck, mv; in >> id >> lab >> deck; std::getline(in, mv); for (char& c : mv) if (c == ',') c = ' '; if (!lines.contains(id)) deals.emplace_back(id, deck); lines[id].push_back({lab, mv}); }
    std::atomic<std::size_t> next{0}; std::mutex mu; std::vector<std::jthread> pool;
    for (int t = 0; t < atoi(a[3]); ++t) pool.emplace_back([&] { for (std::size_t i; (i = next++) < deals.size();) { const auto r = work(deals[i].first, deals[i].second, lines[deals[i].first], atol(a[1]), std::size_t(atoll(a[2])), a[4], ac > 5 ? atol(a[5]) : atol(a[1])); std::lock_guard g(mu); std::cout << r << std::flush; } });
}
