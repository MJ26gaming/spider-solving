// Undoable moves (docs/no_return.md, theorem 1): whenever the condition used by tools/mistakes and tools/turning holds, the reverse move is legal and restores the exact position; whenever it fails for an ordinary move, no single move restores it.
#include <cstring>
#include <iostream>
#include <memory>
#include <random>
#include "spider/board.hpp"
#include "spider/deal.hpp"
#include "spider/reference.hpp"
using namespace spider;
using B = Board<>;
int main(int ac, char** a) {
    const EvalTables none = expandWeights(Weights{}); auto b = std::make_unique<B>(), q = std::make_unique<B>(); Undo u, v; Move mv[B::kMaxMoves + 1], back[B::kMaxMoves + 1]; std::mt19937_64 g(7); long yes = 0, no = 0, bad = 0;
    for (int game = 0; game < (ac > 1 ? atoi(a[1]) : 400); ++game) {
        const auto p = initialPosition(generateDeck("test-undo", std::uint64_t(game))); b->init(p.stock, none); q->init(p.stock, none); b->load(p);
        for (int step = 0; step < 250; ++step) { const int n = b->moves(mv, true); Packed was; b->save(was);
            for (int i = 0; i < n; ++i) { const Move m = mv[i]; const int rest = b->len[m.from] - m.n; const bool can = !b->completes(m) && (!rest || (rest > b->hidden[m.from] && rankOf(b->card[m.from][rest - 1]) == rankOf(b->card[m.from][rest]) + 1));
                b->make(m, u); Packed now; b->save(now); b->unmake(u); q->load(now); const int k = q->moves(back, true); bool found = false, reverse = false;
                for (int j = 0; j < k; ++j) { q->make(back[j], v); Packed x; q->save(x); q->unmake(v); if (!std::memcmp(&x, &was, sizeof x)) { found = true; reverse |= back[j].from == m.to && back[j].to == m.from && back[j].n == m.n; } }
                (can ? yes : no)++; bad += can ? !reverse : found; }
            const bool deal = b->canDeal() && (!n || g() % 25 == 0); if (deal) b->make(Move::deal(), u); else if (n) b->make(mv[g() % std::uint64_t(n)], u); else break; } }
    std::cout << yes << " undoable moves, " << no << " others, " << bad << " wrong\n"; return bad || !yes || !no;
}
