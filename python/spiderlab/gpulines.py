"""Shortest winning line per deal from GPU beam output that used starting lines ("id#n"). python -m spiderlab.gpulines DEALS OUT FILE...   Every line is replayed first."""
import json
import sys

from .milestones import replay

decks = dict(l.split()[:2] for l in open(sys.argv[1]))
best, n = {}, 0
for f in sys.argv[3:]:
    for l in open(f):
        r = json.loads(l)
        if r["status"] == "SOLVED":
            i, m = r["id"].split("#")[0], r["solution"].split()
            assert "W" in replay(decks[i], m), r["id"]
            n += 1
            if i not in best or len(best[i]) > len(m):
                best[i] = m
open(sys.argv[2], "w").writelines(f"LINE {i} {' '.join(m)}\n" for i, m in sorted(best.items(), key=lambda x: int(x[0])))
print(n, "winning lines replayed;", len(best), "deals:", *sorted(best, key=int))
