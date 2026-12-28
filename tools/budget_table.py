"""Early starts at equal beam states (1.6 million per deal), 115 test deals. python tools/budget_table.py OUT.md"""
import collections
import json
import sys
from math import comb

D = [l.split()[0] for l in open("data/qT.txt")]
A = [("one beam, no early start", "root", "1,000,000 x 1"), ("row 1", "row1", "8,000 x 200"), ("row 2", "row2", "8,000 x 200"), ("row 3", "bench", "8,000 x 200"), ("row 4", "row4", "8,000 x 200"), ("row 5", "row5", "8,000 x 200"),
     ("row 3", "w500", "500 x 3,200"), ("row 3", "w2000", "2,000 x 800"), ("row 3", "w32000", "32,000 x 50")]
say = ["# Early starts at equal numbers of beam states\n\nWritten by `tools/budget_table.py`. **Exploratory.** 1.6 million states of beam width per deal (the single beam: 1 million). Row 1 has fewer than 200 positions in some deals.\n", "| Starts after | width x starts | fresh, 73 | resistant, 42 | starts that win | GPU seconds |", "|---|---|---:|---:|---:|---:|"]
won, n = {}, {}
for name, f, setting in A:
    w, c, g = collections.Counter(), collections.Counter(), 0
    for l in open(f"data/gq/{f}.out"):
        x = json.loads(l)
        d = x["id"].split("#")[0]
        c[d] += 1
        w[d] += x["status"] == "SOLVED"
        g += x["gpu"]
    won[f], n[f] = w, c
    say.append(f"| {name} | {setting} | {sum(w[d] > 0 for d in D if d[0] == 'f')} | {sum(w[d] > 0 for d in D if d[0] == 'p')} | {100 * sum(w.values()) / sum(c.values()):.1f}% | {g:.0f} |")
say.append("\nExpected deals won (of 115) with only k of the starts, row 3 unless named:\n\n| k | " + " | ".join(("row 1", "row 2", "row 3", "row 4")) + " |\n|---:|---:|---:|---:|---:|")
for k in (1, 5, 10, 25, 50, 100, 200):
    say.append(f"| {k} | " + " | ".join(f"{sum(1 - comb(n[f][d] - won[f][d], min(k, n[f][d])) / comb(n[f][d], min(k, n[f][d])) for d in D if n[f][d]):.1f}" for f in ("row1", "row2", "bench", "row4")) + " |")
u = {d for f in ("row1", "row2", "bench", "row4", "row5") for d in D if won[f][d]}
say.append(f"\nAll five rows together (five times the cost): {len(u)} of 115.")
open(sys.argv[1], "w").write("\n".join(say) + "\n")
print("\n".join(say))
