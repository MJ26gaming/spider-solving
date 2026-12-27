"""Deck features against outcome. features(deck) uses only the deal, no search."""
import sqlite3
import sys

import numpy as np

RANK = {c: i for i, c in enumerate("A23456789TJQK", 1)}


def features(deck):
    r = [RANK[c] for c in deck[::2]]
    su = deck[1::2]
    rows = [r[44:54]] + [r[54 + 10 * k:64 + 10 * k] for k in range(5)]  # initial tops, then stock rows
    srows = [su[44:54]] + [su[54 + 10 * k:64 + 10 * k] for k in range(5)]
    place = [sum(min(x.count(v), x.count(v + 1)) for v in range(1, 13)) for x in rows]
    suited = sum(sum(1 for a, s in set(zip(x, t)) if (a + 1, s) in set(zip(x, t))) for x, t in zip(rows, srows))
    col = [r[c::10][:6 if c < 4 else 5] for c in range(10)]
    return {"placeable cards, initial tops": place[0], "placeable cards, all six rows": sum(place), "poorest row": min(place), "same-suit neighbours, all rows": suited,
            "kings on top or in stock rows": sum(x.count(13) for x in rows), "aces in the six rows": sum(x.count(1) for x in rows),
            "distinct ranks per row (mean)": sum(len(set(x)) for x in rows) / 6, "kings at the bottom of a column": sum(c[0] == 13 for c in col),
            "kings hidden above the bottom": sum(c[1:-1].count(13) for c in col)}


if __name__ == "__main__":
    con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    solved_at = {(d, i): (s, k) for d, i, s, k in con.execute(
        "SELECT a.dataset,a.idx,MIN(CASE WHEN status='SOLVED' THEN width END),SUM(status='SOLVED') FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.name IN ('dev-10k-gpu','rehearsal','validation-gpu') GROUP BY 1,2")}
    g = {"won at width 200": [], "needed 2,000": [], "needed 16,384": [], "needed wider or unresolved": []}
    for d, i, deck in con.execute("SELECT dataset,idx,deck FROM deals WHERE dataset IN ('dev','validation')"):
        w = solved_at[d, i][0]
        g["won at width 200" if w == 200 else "needed 2,000" if w == 2000 else "needed 16,384" if w == 16384 else "needed wider or unresolved"].append(features(deck))
    g["structurally lost"] = [features(l.split()[2]) for f in sys.argv[2:] for l in open(f)]
    names = list(next(iter(g.values()))[0])
    print("| Feature (mean) | " + " | ".join(f"{k} (n={len(v):,})" for k, v in g.items()) + " |\n|---|" + "---:|" * len(g))
    for q in names:
        print(f"| {q} | " + " | ".join(f"{np.mean([x[q] for x in v]):.2f}" for v in g.values()) + " |")
    q = "placeable cards, all six rows"
    print(f"\n{q}, 1% / 50% / 99%:", {k: [int(x) for x in np.percentile([f[q] for f in v], [1, 50, 99])] for k, v in g.items()})
