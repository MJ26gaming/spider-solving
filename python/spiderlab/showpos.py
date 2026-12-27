"""Position after a line of moves, bottom card first, hidden cards before '|'. python -m spiderlab.showpos WITNESSES.csv DEAL MILESTONE"""
import csv
import sys

from .verify import R

V = {c: i + 1 for i, c in enumerate(R)}


def position(deck, moves):
    c = [deck[i:i + 2] for i in range(0, 208, 2)]
    col = [c[k:54:10] for k in range(10)]
    down, dealt, runs = [len(x) - 1 for x in col], 0, []

    def tidy(k):
        x = col[k]
        if len(x) - down[k] >= 13 and all(V[y[0]] == i + 1 and y[1] == x[-1][1] for i, y in enumerate(reversed(x[-13:]))):
            runs.append(x[-1][1])
            del x[-13:]
        if x and len(x) == down[k]:
            down[k] -= 1

    for m in moves:
        if m == "D":
            assert all(col) and dealt < 5
            for k in range(10):
                col[k].append(c[54 + 10 * dealt + k])
            dealt += 1
            for k in range(10):
                tidy(k)
        else:
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            x = col[f][-q:]
            assert f != t and 1 <= q <= len(col[f]) - down[f] and all(V[a[0]] == V[b[0]] + 1 and a[1] == b[1] for a, b in zip(x, x[1:])) and (not col[t] or V[col[t][-1][0]] == V[x[0][0]] + 1)
            del col[f][-q:]
            col[t] += x
            tidy(f)
            tidy(t)
    assert sum(map(len, col)) + 50 - 10 * dealt + 13 * len(runs) == 104, "cards not conserved"
    for s in "CDHS":
        for r in R:
            assert sum(x.count(r + s) for x in col) + c[54 + 10 * dealt:].count(r + s) + runs.count(s) == 2, f"wrong number of {r + s}"
    return col, down, dealt, runs


if __name__ == "__main__":
    for r in csv.DictReader(open(sys.argv[1])):
        if (r["index"], r["milestone"]) == (sys.argv[2], sys.argv[3]):
            col, down, dealt, runs = position(r["deck"], r["line"].split())
            print(f"deal {r['index']} {r['milestone']} after {r['moves']} moves: rows dealt {dealt}, runs {runs}, cards {sum(map(len, col))}, hidden {sum(down)}, empty {sum(not x for x in col)}")
            for x, d in zip(col, down):
                print("  ", " ".join(x[:d]), "|", " ".join(x[d:]))
