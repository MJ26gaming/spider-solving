"""Certificate that lists EVERY position at the start of each stock stage, for losscheck -u. python -m spiderlab.fullcert DECK > FILE

Only for deals with no empty column or completed run before the last stock row. Shares no code with the C++ and C programs."""
import sys

from .checkloss import parse, run_done, successors

deck = sys.argv[1]
cols, rows = parse(deck)
layer = {(tuple(cols), tuple(len(c) - 1 for c in cols))}
print(f"spiderloss 1\nclaim no-win\ndeck {deck}")
text = {16 * s + r: "A23456789TJQK"[r - 1] + "CDHS"[s] for s in range(4) for r in range(1, 14)}
for stage in range(6):
    print(f"stage {stage} {len(layer)}")
    for c, d in sorted(layer):
        print("/".join(f"{k}|" + "".join(text[x] for x in y) for y, k in zip(c, d)))
    if stage == 5:
        break
    seen, todo, nxt = set(layer), list(layer), set()
    while todo:
        p, d = todo.pop()
        q = tuple(x + rows[stage][k:k + 1] for k, x in enumerate(p))
        if any(run_done(q[k], d[k]) for k in range(10)):
            sys.exit("a run can be completed before the last row's play: not covered")
        nxt.add((q, d))
        for p2, d2, event in successors(p, d):
            if event:
                sys.exit("an event is possible before the last row: not covered")
            if (p2, d2) not in seen:
                seen.add((p2, d2))
                todo.append((p2, d2))
    layer = nxt
print("end")
