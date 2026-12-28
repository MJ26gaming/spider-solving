"""Stored lines of deals that are known to be winnable, with their stored wins, for tools/turning: "id label deck moves". python tools/failed_lines.py OUT
ids: p = primary, r = replication. The wins of early starts and backtracking alternatives in data/ are added as further W lines (up to 40 per deal)."""
import csv
import glob
import json
import pathlib
import re
import sys

R = pathlib.Path(__file__).resolve().parents[1]
ok = re.compile(r"D|\d\d[0-9a-dA-D]")
deck, lines, wins = {}, {}, {}
for c, here, f0 in (("p", "open72", "open72.txt"), ("r", "replication-open", "open153.txt")):
    d = {c + a: b for a, b in (l.split() for l in open(R / "reports" / here / f0))}
    deck.update(d)
    for f in sorted(glob.glob(str(R / "reports" / here / "*/*.txt"))):
        for l in open(f, errors="ignore"):
            x = l.split()
            i = c + x[0].split("#")[0] if x else ""
            if len(x) > 2 and i in d and re.fullmatch(r"[A-Z]+\d*S?", x[1]) and all(ok.fullmatch(m) for m in x[2:]):
                lines.setdefault(i, {}).setdefault(tuple(x[2:]), x[1])
back = {b: a for a, b in deck.items()}
for x in csv.DictReader(open(R / "reports/open72/witnesses.csv")):
    if x["milestone"] == "W":
        wins.setdefault("p" + x["index"], set()).add(tuple(x["line"].split()))
for l in open(R / "reports/replication-open/wins.txt"):
    d, m = l.rstrip("\n").split("\t")
    wins.setdefault(back[d], set()).add(tuple(m.split()))
for f in glob.glob(str(R / "data/gq/b*.out")) + glob.glob(str(R / "data/early/*.out")) + glob.glob(str(R / "data/gq/prefix_*.out")):
    for l in open(f):
        if '"SOLVED"' in l:
            x = json.loads(l)
            i = x["id"].split("#")[0]
            if i in deck and len(wins.get(i, ())) < 40:
                wins.setdefault(i, set()).add(tuple(x["solution"].split()))
n = 0
with open(sys.argv[1], "w") as f:
    for i in sorted(wins):
        for m in sorted(wins[i]):
            f.write(f"{i} W {deck[i]} {' '.join(m)}\n")
        for m, lab in sorted(lines.get(i, {}).items(), key=lambda z: -len(z[0])):
            if m not in wins[i]:
                n += 1
                f.write(f"{i} {lab} {deck[i]} {' '.join(m)}\n")
print(len(wins), "winnable deals,", sum(map(len, wins.values())), "wins,", n, "other lines")
