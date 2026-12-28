"""Analysis of the start-choice validation, as fixed in reports/early-starts/protocol_validation.md. python tools/validate_starts.py DATADIR OUTDIR (written before the arms were run)
DATADIR has hard.txt and, per arm, ARM.txt (starts) and ARM.out (gpubeam), and w128.out."""
import csv
import json
import sys
from math import comb

import numpy as np

data, out = sys.argv[1], sys.argv[2]
sys.path.insert(0, "python")
from spiderlab.verify import verify  # noqa: E402

ARMS = {"R": "random", "B": "best-rated", "D": "evaluation + distance", "V": "distance only", "T": "random in the best tenth", "N": "neighbours of one random start"}
deck = dict(l.split() for l in open(f"{data}/hard.txt"))
deals = list(deck)
wide = {x["id"]: x["status"] == "SOLVED" for x in map(json.loads, open(f"{data}/w128.out"))}
won, gpu, runs, state, bad = {}, {}, {}, {}, 0
for a in ARMS:
    lines = {l.split()[0]: l.split()[2] for l in open(f"{data}/{a}.txt")}
    order = {k: i for i, k in enumerate(lines)}
    v = {d: [] for d in deals}
    checked = set()
    for x in map(json.loads, open(f"{data}/{a}.out")):
        d = x["id"].split("#")[0]
        ok = x["status"] == "SOLVED"
        if ok and d not in checked:  # one winning line per deal and arm is replayed in full, from the first position
            ok = verify(deck[d], x["solution"]) is None  # the line of gpubeam includes the start
            bad += not ok
            if ok:
                checked.add(d)
        v[d].append((order[x["id"]], int(x["id"].split("_")[1]), ok, x["gpu"], lines[x["id"]]))
    assert len(lines) == sum(map(len, v.values())), a
    runs[a] = {d: sorted(z) for d, z in v.items()}
    won[a] = np.array([any(z[2] for z in v[d]) for d in deals])
    gpu[a] = np.array([sum(z[3] for z in v[d]) for d in deals])
g = np.random.default_rng(1)
boot = g.integers(0, len(deals), (10000, len(deals)))


def mcnemar(a, b):
    x, y = int((won[a] & ~won[b]).sum()), int((won[b] & ~won[a]).sum())
    n = x + y
    return x, y, min(1.0, 2 * sum(comb(n, k) for k in range(min(x, y) + 1)) / 2**n) if n else 1.0


def equal_cost(a):
    """Expected win if the arm's starts are run in random order until the GPU time of arm R for this deal is used up; an arm that is cheaper keeps its own result."""
    r = np.zeros(len(deals))
    for i, d in enumerate(deals):
        z = runs[a][d]
        n, s = len(z), sum(q[2] for q in z)
        k = min(n, int(n * gpu["R"][i] / gpu[a][i])) if gpu[a][i] else 0
        r[i] = 1 - comb(n - s, k) / comb(n, k)
    return r


say = [f"{len(deals)} hard deals; one replayed win per deal and arm, {bad} failures. A beam of width 128,000 wins {sum(wide[d] for d in deals)}.\n", "| Arm | deals won | of those the wide beam misses | starts that win | GPU seconds | deals won at the GPU time of R |\n|---|---:|---:|---:|---:|---:|"]
res = np.array([not wide[d] for d in deals])
for a, name in ARMS.items():
    w = [q[2] for d in deals for q in runs[a][d]]
    say.append(f"| {a}: {name} | {won[a].sum()} | {(won[a] & res).sum()} of {res.sum()} | {100 * np.mean(w):.1f}% | {gpu[a].sum():.0f} | {equal_cost(a).sum():.1f} |")
x, y, p = mcnemar("D", "R")
diff = (won["D"].astype(int) - won["R"])[boot].sum(1)
say.append(f"\n**Primary: D against R.** Only D {x}, only R {y}; exact McNemar p = {p:.3g}; difference {x - y:+d} deals, 95% bootstrap {np.percentile(diff, 2.5):+.0f} to {np.percentile(diff, 97.5):+.0f}.\n")
sec = [("B", "R"), ("T", "B"), ("N", "R"), ("V", "D")]
ps = sorted((mcnemar(*s)[2], s) for s in sec)
holm, top = {}, 0
for i, (p, s) in enumerate(ps):
    top = max(top, min(1, p * (len(ps) - i)))
    holm[s] = top
say.append("| Secondary | only first | only second | p | p, Holm |\n|---|---:|---:|---:|---:|")
for s in sec:
    x, y, p = mcnemar(*s)
    say.append(f"| {s[0]} against {s[1]} | {x} | {y} | {p:.3g} | {holm[s]:.3g} |")
say.append("\n**Mixtures** of the b best-rated and 200 - b random starts, expected deals won:\n\n| b | deals | difference to R, 95% bootstrap |\n|---:|---:|---:|")
for b in (12, 20):
    m = np.zeros(len(deals))
    for i, d in enumerate(deals):
        B = sorted(runs["B"][d], key=lambda z: z[1])[:b]
        have = {z[4] for z in B}
        rest = [z for z in runs["R"][d] if z[4] not in have]
        n, s, k = len(rest), sum(z[2] for z in rest), min(200 - len(B), len(rest))
        m[i] = 1 if any(z[2] for z in B) else 1 - comb(n - s, k) / comb(n, k)
    e = (m - won["R"])[boot].sum(1)
    say.append(f"| {b} | {m.sum():.1f} | {(m - won['R']).sum():+.1f} ({np.percentile(e, 2.5):+.1f} to {np.percentile(e, 97.5):+.1f}) |")
text = "\n".join(say)
print(text)
open(f"{out}/validation.md", "w").write("# Validation of the choice of starts on fresh deals\n\nWritten by `tools/validate_starts.py`; protocol: `protocol_validation.md`.\n\n" + text + "\n")
with open(f"{out}/validation_per_deal.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["index", "wide_beam_won"] + [f"{a}_{k}" for a in ARMS for k in ("starts", "won", "gpu_s")])
    for i, d in enumerate(deals):
        w.writerow([d, int(wide[d])] + [q for a in ARMS for q in (len(runs[a][d]), sum(z[2] for z in runs[a][d]), f"{gpu[a][i]:.3f}")])
