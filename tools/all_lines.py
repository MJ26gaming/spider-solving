"""All distinct stored lines of the open deals, for tools/backtrack: "id label deck moves". python tools/all_lines.py primary|replication OUT"""
import glob
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parents[1] / "reports"
here = root / ("open72" if sys.argv[1] == "primary" else "replication-open")
deck = dict(l.split() for l in open(here / "open_now.txt"))
seen = {}
for f in sorted(glob.glob(str(here / "*/*.txt"))):
    for l in open(f, errors="ignore"):
        x = l.split()
        if len(x) > 2 and re.fullmatch(r"[ER]\d|XS?", x[1]) and x[0].split("#")[0] in deck:
            seen.setdefault((x[0].split("#")[0], tuple(x[2:])), x[1])
keep = [k for k in seen]
lines = {}
for i, m in keep:
    lines.setdefault(i, []).append(m)
n = 0
with open(sys.argv[2], "w") as f:
    for i in sorted(lines, key=int):
        for m in sorted(lines[i], key=len, reverse=True):
            n += 1
            f.write(f"{i} {seen[i, m]} {deck[i]} {' '.join(m)}\n")
print(n, "lines of", len(lines), "deals; without a line:", *(i for i in deck if i not in lines))
