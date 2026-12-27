"""Practical usefulness of the sufficient condition (H5) on verified winning lines. python -m spiderlab.h5study DB EXPERIMENT PER_STAGE OUT_DIR PROCS   (needs build/h5cost)

PER_STAGE lines are drawn at random (seed 5) from each beam step of the experiment; 0 takes all."""
import csv
import io
import random
import sqlite3
import statistics as st
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

path, name, per, out, procs = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4], int(sys.argv[5])
con = sqlite3.connect(f"file:{path}?mode=ro&immutable=1", uri=True)
e, data = con.execute("SELECT id,dataset FROM experiments WHERE name=?", (name,)).fetchone()
ids = {}
for i, s in con.execute("SELECT idx,stage FROM attempts WHERE experiment=? AND status='SOLVED'", (e,)):
    ids.setdefault(s, []).append(i)
g = random.Random(5)
lines = []
for s in sorted(ids):
    pick = sorted(ids[s]) if not per or len(ids[s]) <= per else sorted(g.sample(sorted(ids[s]), per))
    for i in pick:
        d, sol = con.execute("SELECT deck,solution FROM attempts JOIN deals USING(dataset,idx) WHERE dataset=? AND idx=? AND experiment=? AND status='SOLVED'", (data, i, e)).fetchone()
        lines.append(f"{i} {s} {d}\t{sol}\n")
with ThreadPoolExecutor(procs) as ex:
    parts = list(ex.map(lambda k: subprocess.run(["build/h5cost"], input="".join(lines[k::procs]), text=True, capture_output=True, check=True).stdout, range(procs)))
rows = [{k: float(v) for k, v in r.items()} for p in parts for r in csv.DictReader(io.StringIO(p))]
rows.sort(key=lambda r: (r["stage"], r["index"]))
assert len(rows) == len(lines)
with open(f"{out}/h5_{name}.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(rows[0])
    w.writerows([f"{v:.0f}" for v in r.values()] for r in rows)


def q(v, *ps):
    v = sorted(v)
    return " / ".join(f"{v[min(len(v) - 1, int(p * len(v)))]:,.0f}" for p in ps)


L = [f"Source: `{name}`, {len(rows):,} winning lines ({'all' if not per else f'at most {per:,} per beam step, random'}). Each cell with three numbers: 10th percentile / median / 90th percentile.", ""]
head = ["Measure"] + [f"Step {s} ({sum(r['stage'] == s for r in rows):,})" for s in sorted(ids)]
L += ["| " + " | ".join(head) + " |", "|---|" + "---:|" * len(ids)]
grp = [[r for r in rows if r["stage"] == s] for s in sorted(ids)]


def row(title, f):
    L.append(f"| {title} | " + " | ".join(f(x) for x in grp) + " |")


P = (.1, .5, .9)
S = lambda x: [r for r in x if r["strict_at"] >= 0]
G = lambda x: [r for r in x if r["greedy_at"] >= 0]
row("**Theorem as stated**: lines that ever satisfy it", lambda x: f"{len(S(x)) / len(x):.1%}")
row("Cards remaining then", lambda x: q([r["strict_cards"] for r in S(x)], *P))
row("Moves remaining in the original line", lambda x: q([r["strict_moves_left"] for r in S(x)], *P))
row("**Constructive program**: lines it completes", lambda x: f"{len(G(x)) / len(x):.1%}")
row("Cards remaining at first success", lambda x: q([r["greedy_cards"] for r in G(x)], *P))
row("Cards still face down", lambda x: q([r["greedy_hidden"] for r in G(x)], *P))
row("Moves remaining in the original line", lambda x: q([r["greedy_moves_left"] for r in G(x)], *P))
row("Moves the construction uses instead", lambda x: q([r["greedy_line"] for r in G(x)], *P))
row("Success right after the last stock row", lambda x: f"{sum(r['after_row'] == 0 for r in G(x)) / len(x):.1%}")
row("Share of the line's moves saved from search", lambda x: f"{sum(r['greedy_moves_left'] for r in G(x)) / sum(r['line'] for r in x):.1%}")
row("Static test, ns per position (mean)", lambda x: f"{st.mean(r['test_ns'] for r in x):.0f}")
row("Failed attempt, ns (mean)", lambda x: f"{st.mean([r['try_ns'] for r in x if r['tries']] or [0]):,.0f}")
row("Successful construction, ns (median)", lambda x: f"{st.median(r['build_ns'] for r in G(x)):,.0f}")
open(f"{out}/h5_{name}.md", "w").write("\n".join(L) + "\n")
print("\n".join(L))
