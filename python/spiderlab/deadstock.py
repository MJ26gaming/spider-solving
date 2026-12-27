"""Constructed standard deals that are lost whatever happens before the first stock row ("dead stock").

Lemma. Let the stock hold no ace, and let
 (a) in every stock row no two cards have adjacent ranks;
 (b) for rows 2..5: the card does not lie on the next higher card of its own suit (the card dealt to the same column one row earlier);
 (c) for every card w of row 1 and every h > w such that row 1 holds a card of rank h + 1: both copies of some card (suit of w, rank q), w < q <= h, are in the stock.
Then no player move is possible after the first stock row, so the deal is lost.
Proof. A row can be dealt only when all ten columns are occupied, and afterwards every column ends in the card just dealt, so no column is empty. No run is finished by a deal, because its last
card would be an ace. A move takes a suited run with lowest card w (a dealt card) and highest card h and needs an open card of rank h + 1, which is a card of the same row.
h = w contradicts (a). If h > w, then w lies on the next card of its suit. In row 1 all cards of the suit from w + 1 to h lie in the columns, against (c). In a later row the card under w is, by
induction (no move since the row before), the card dealt before it, against (b). So nothing moves, the next row meets the same position type, and after the fifth row there is no move and no stock.
At most 54 cards were in play before the first row, so at most four runs are done. The game is not won. If the stock is never dealt, its 50 cards stay and the game is not won either.  QED"""
import random

from .verify import R

V = {c: i + 1 for i, c in enumerate(R)}


def dead(deck):
    """Do the conditions of the lemma hold?"""
    c = [deck[i:i + 2] for i in range(0, 208, 2)]
    rows = [c[i:i + 10] for i in range(54, 104, 10)]
    stock = c[54:]
    if any(x[0] == "A" for x in stock):
        return False
    for r in rows:
        v = {V[x[0]] for x in r}
        if any(a + 1 in v for a in v):
            return False
    for a, b in zip(rows, rows[1:]):
        if any(x[1] == y[1] and V[x[0]] == V[y[0]] + 1 for x, y in zip(a, b)):
            return False
    first = {V[x[0]] for x in rows[0]}
    for w in rows[0]:
        for h in range(V[w[0]] + 1, 13):
            if h + 1 in first and not any(stock.count(R[q - 1] + w[1]) == 2 for q in range(V[w[0]] + 1, h + 1)):
                return False
    return True


def build(seed):
    """Both spade runs, all aces and 22 others in the columns; twos and kings of the other suits in row 1; their queens in the stock."""
    g = random.Random(seed)
    first = ["2" + s for s in "CDH"] * 2 + ["KC", "KD"] * 2
    others = [r + s for r in "3456789TJ" for s in "CDH"] * 2
    while True:
        g.shuffle(first)
        g.shuffle(others)
        pool = others[:34] + ["Q" + s for s in "CDH"] * 2
        odd, even = [x for x in pool if V[x[0]] % 2], [x for x in pool if V[x[0]] % 2 == 0]
        if len(odd) != 20:
            continue
        g.shuffle(odd)
        g.shuffle(even)
        stock = first + even[:10] + odd[:10] + even[10:] + odd[10:]
        tab = ["A" + s for s in "CDHS"] * 2 + [r + "S" for r in R[1:]] * 2 + others[34:] + ["KH"] * 2
        tab.sort(key=lambda x: -V[x[0]] + g.gauss(0, 2.5))
        deck = "".join(tab + stock)
        if dead(deck):
            return deck


if __name__ == "__main__":
    import sys
    for n in range(int(sys.argv[1]), int(sys.argv[2])):
        print(f"dead{n}", build(n))
