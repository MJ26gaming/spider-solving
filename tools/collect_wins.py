"""Moves wins of GPU beams and quality-diversity runs into the evidence folders. Deals are named pINDEX (primary) or rINDEX (replication).
python tools/collect_wins.py NAME FILE...   GPU output (JSON; the start of each line of play is looked up in STARTS files given as starts:FILE) or qd output (LINE rows).
Every line is replayed from the original deck by spiderlab.milestones; only complete wins are written, the shortest per deal, to reports/{open72,replication-open}/runs/NAME.txt."""
import json
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "python"))
from spiderlab.milestones import replay  # noqa: E402

deck = {}
for c, f in (("p", "open72/open72.txt"), ("r", "replication-open/open153.txt")):
    for l in open(root / "reports" / f):
        i, d = l.split()
        deck[c + i] = d
start, best, seen = {}, {}, 0
for a in sys.argv[2:]:
    if a.startswith("starts:"):
        for l in open(a[7:]):
            w = l.split()
            start[w[0]] = (w[1], w[2].split(",") if len(w) > 2 else [])
for a in sys.argv[2:]:
    if a.startswith("starts:"):
        continue
    for l in open(a):
        if l.startswith("{"):
            x = json.loads(l)
            if x["status"] != "SOLVED":
                continue
            i, sol = x["id"].split("#")[0], x["solution"].split()
            assert start[x["id"]][0] == deck[i]
            cand = [sol, start[x["id"]][1] + sol]  # solution with or without the starting moves
        elif l.startswith("LINE "):
            w = l.split()
            i, cand = w[1], [w[2:]]
        else:
            continue
        seen += 1
        ok = False
        for m in cand:
            try:
                n = replay(deck[i], m).get("W")
            except ValueError:
                continue
            if n:
                ok = True
                if i not in best or len(best[i]) > n:
                    best[i] = m[:n]
        assert ok, f"{i}: reported win does not replay"
for c, f in (("p", "open72"), ("r", "replication-open")):
    L = [f"LINE {i[1:]} {' '.join(m)}\n" for i, m in sorted(best.items()) if i[0] == c]
    if L:
        (root / "reports" / f / "runs" / (sys.argv[1] + ".txt")).write_text("".join(L))
print(seen, "wins replayed;", len(best), "deals:", *sorted(best))
