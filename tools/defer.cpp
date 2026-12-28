// defer WIDTH SECONDS < "id deck losing-move prefix moves": is it the automatic removal that loses? For a move that completes a run and is proved losing.
// Variant: this one run stays on the table instead of leaving at once. All later rules are unchanged; a run completed later, also this one again after it was split or moved, leaves at once.
// The player may also remove the run at any later time. A win found here never needs that extra right; a loss claimed here covers it, because the relaxed game of the support rule lets a finished run leave or stay.
// Prints id, position, move, undoable (1: the old position can be restored, so the variant is winnable by theorem 1), verdict of the support rule on the variant position, beam result, winning moves after the losing move.
#include <iostream>
#include <memory>
#include <sstream>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
#include "spider/search.hpp"
#include "spider/support_memo.hpp"
using namespace spider;
int main(int, char** a) {
    const EvalTables w = expandWeights(defaultWeights()); auto b = std::make_unique<Board<>>(); const int kings[4] = {2, 2, 2, 2};
    for (std::string l; std::getline(std::cin, l);) { std::istringstream in(l); std::string id, deck, mv, rest; in >> id >> deck >> mv; std::getline(in, rest); const auto line = parseMoves(rest); const Move m = parseMoves(mv)[0]; const auto p0 = initialPosition(parseDeck(deck)); b->init(p0.stock, w); b->load(p0); Undo u; for (Move x : line) b->make(x, u);
        if (!b->completes(m)) { std::cout << id << " not a completion\n"; continue; }
        const int left = b->len[m.from] - m.n; const bool undo = !left || (left > b->hidden[m.from] && rankOf(b->card[m.from][left - 1]) == rankOf(b->card[m.from][left]) + 1);
        Packed p; b->save(p); std::vector<Card> col[10]; std::size_t at = 0; for (int c = 0; c < 10; ++c) for (int k = 0; k < p.len[c]; ++k) col[c].push_back(p.cards[at++]);
        col[m.to].insert(col[m.to].end(), col[m.from].end() - m.n, col[m.from].end()); col[m.from].resize(std::size_t(left)); if (left && p.hidden[m.from] == left) --p.hidden[m.from];
        at = 0; for (int c = 0; c < 10; ++c) { p.len[c] = decltype(p.len[c] + 0)(col[c].size()); for (Card x : col[c]) p.cards[at++] = x; } b->load(p);
        SupportMemo<10, 13> memo(1u << 20); const Fate f = memo(*b, 200000, kings); SolverConfig c; c.algorithm = "beam"; c.beam.width = atoi(a[1]); Limits lim; lim.seconds = atof(a[2]); const auto r = solve(b->position(), c, lim);
        std::cout << id << '\t' << line.size() << '\t' << mv << '\t' << undo << '\t' << (f == Fate::LOST ? "LOST" : f == Fate::OPEN ? "OPEN" : "UNKNOWN") << '\t' << statusName(r.status) << '\t' << movesText(r.solution) << std::endl; }
}
