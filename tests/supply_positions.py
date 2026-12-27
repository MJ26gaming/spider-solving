"""Positions on known winning lines before the first emptied column or completed run, for certify/losscheck.c's supply rule, which must condemn none of them. python tests/supply_positions.py LINES EVERY < nothing; LINES: "id deck moves"."""
import sys
sys.path.insert(0, "python")
from spiderlab.verify import R  # noqa: E402

V = {c: i + 1 for i, c in enumerate(R)}
for l in open(sys.argv[1]):
    _, deck, *moves = l.split()
    c = [deck[i:i + 2] for i in range(0, 208, 2)]
    col, down, dealt, n = [c[k:54:10] for k in range(10)], None, 0, 0
    down = [len(x) - 1 for x in col]
    print("deck", deck)
    show = lambda: print(f"stage {dealt} 1\n" + "/".join(f"{d}|{''.join(x)}" for d, x in zip(down, col)))
    show()
    for m in moves:
        n += 1
        if m == "D":
            for k in range(10):
                col[k].append(c[54 + 10 * dealt + k])
            dealt += 1
            for k in range(10):
                x = col[k]
                if len(x) - down[k] >= 13 and all(V[y[0]] == i + 1 and y[1] == x[-1][1] for i, y in enumerate(reversed(x[-13:]))):
                    m = "event"
        else:
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            col[t] += col[f][-q:]
            del col[f][-q:]
            x = col[t]
            if not col[f] or (len(x) - down[t] >= 13 and all(V[y[0]] == i + 1 and y[1] == x[-1][1] for i, y in enumerate(reversed(x[-13:])))):
                break
            down[f] = min(down[f], len(col[f]) - 1)
        if m == "event":
            break
        show()
