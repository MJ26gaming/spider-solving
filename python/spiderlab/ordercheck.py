"""Order rule, written from the argument in docs/proofs.md and sharing no code with the C++ programs. python -m spiderlab.ordercheck DECK

Claim proven: from the first position no column can ever be emptied and no run completed. Until such an event every column keeps a card that has never moved, and:
 1. a move takes a suited run and puts it on a card of the next rank (there is no empty column), so kings never move;
 2. a face-down card is turned up only after the card on top of it has left. So cards of the first layout leave a column one at a time;
 3. a card dealt from the stock onto cards that never moved can leave together with them only if they form one suited run (gaps may have been filled by cards that moved).
The program collects, row by row, every card that MIGHT ever move, giving moved cards full freedom. If no column runs out of cards that cannot move, and no king can get its whole suit, the deal is lost."""
import sys

R = "A23456789TJQK"


def order_rule(deck, tell=None):
    """True if the rule proves the deal lost. tell(row, card, column, target rank) is called for each card that might move."""
    c = [(R.index(deck[i]) + 1, deck[i + 1]) for i in range(0, 208, 2)]
    fixed = [[(x, "root") for x in c[k:54:10]] for k in range(10)]  # cards not yet known to be able to move, bottom first
    loose = set()  # (rank, suit) of cards that might move: assumed to be anywhere, in any order
    for row in range(6):
        if row:
            for k in range(10):
                fixed[k].append((c[44 + 10 * row + k], "stock"))
        again = True
        while again:
            again = False
            for k in range(10):
                col = fixed[k]
                unit = []  # fixed cards that would leave together, top first
                for x, kind in reversed(col):
                    if unit:
                        (yr, ys), ykind = unit[-1]
                        gap = [(q, x[1]) for q in range(yr + 1, x[0])]
                        if ys != x[1] or yr >= x[0] or (ykind == "root") or (gap and not all(g in loose for g in gap)):
                            break
                    unit.append((x, kind))
                    if x[0] == 13:
                        if all((q, x[1]) in loose for q in range(1, unit[0][0][0])):
                            return False  # a run might be completed here
                        break
                    open_ranks = {q for q, _ in loose} | {fixed[j][-1][0][0] for j in range(10) if j != k}
                    if x[0] + 1 in open_ranks:
                        for y, _ in unit:
                            loose.add(y)
                            if tell:
                                tell(row, y, k, x[0] + 1)
                        del col[-len(unit):]
                        again = True
                        break
                if not col:
                    return False  # this column might be emptied
    if tell:
        tell(None, fixed, None, None)
    return True


if __name__ == "__main__":
    def show(row, x, k, t):
        if row is None:
            for k, col in enumerate(x):
                print(f"column {k} never loses:", " ".join(R[r - 1] + s + ("*" if kind == "stock" else "") for (r, s), kind in col))
        else:
            print(f"after {row} stock rows: {R[x[0] - 1] + x[1]} in column {k} might move (onto some {R[t - 1]})")
    print("LOST: no column can be emptied, no run completed" if order_rule(sys.argv[1], show) else "no conclusion")
