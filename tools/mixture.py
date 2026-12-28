"""Mixtures of best-rated and random starting positions, from stored outcomes only (reports/early-starts/README.md). python tools/mixture.py DATADIR OUTDIR
Needs per pool NAME a table DATADIR/NAME.tsv (tools/startinfo) and gpubeam output. No beam is run."""
import csv
import json
import sys

import numpy as np

data, out = sys.argv[1], sys.argv[2]
GQ = {"best": "data/gq/best.out", "random": "data/gq/bench.out", "worst": "data/gq/worst.out"}
T = 200


def load(name):
    res = {}
    for l in open(GQ[name]):
        x = json.loads(l)
        res["_".join(x["id"].split("_")[:1])] = (x["status"] == "SOLVED", x["gpu"])
    P = {}
    for r in csv.DictReader(open(f"{data}/{name}.tsv"), delimiter="\t"):
        i, rank, size = r["id"].split("_")
        won, gpu = res[i]
        P.setdefault(i.split("#")[0], []).append((int(rank), r["hash"], won, gpu, int(size)))
    return P


pools = {n: load(n) for n in GQ}
deals = sorted(pools["random"])


def miss(N, S, k):
    """P(no success) for k of N places without repetition, S successes, k = 0..T (as an array; more than N counts as N)."""
    m = np.ones(T + 1)
    for j in range(1, T + 1):
        m[j] = m[j - 1] * (max(N - S - j + 1, 0) / (N - j + 1) if j <= N else 1)
    return m


def curves(d):
    B, X = sorted(pools["best"][d]), pools["random"][d]
    nb, nr = len(B), len(X)
    # A: the formula of the request: b random ones of the 200 best and r random ones of the random pool
    mb, mr = miss(nb, sum(x[2] for x in B), T), miss(nr, sum(x[2] for x in X), T)
    A = np.array([1 - mb[min(b, nb)] * mr[min(T - b, nr)] for b in range(T + 1)])
    # B: the b best exactly, then random ones that are not among them; C: the same at the GPU time of 200 random starts
    Bv, cost, Cc = np.zeros(T + 1), np.zeros(T + 1), np.zeros(T + 1)
    budget = sum(x[3] for x in X) / nr * min(T, X[0][4])
    top, tcost, hit = set(), 0.0, False
    for b in range(T + 1):
        if b and b <= nb:
            top.add(B[b - 1][1])
            tcost += B[b - 1][3]
            hit |= B[b - 1][2]
        rest = [x for x in X if x[1] not in top]
        n, s = len(rest), sum(x[2] for x in rest)
        m = miss(n, s, T) if n else np.ones(T + 1)
        r = min(T - min(b, nb), n)
        mean = sum(x[3] for x in rest) / n if n else 0
        Bv[b] = 1 if hit else 1 - m[r]
        cost[b] = tcost + r * mean
        k = min(max((budget - tcost) / mean, 0), T, n) if n else 0  # places for random starts, a fraction is interpolated
        lo = int(k)
        q = m[lo] + (k - lo) * ((m[lo + 1] if lo < T else m[lo]) - m[lo])
        Cc[b] = 1 if hit else 1 - q
    return A, Bv, cost, Cc


R = [curves(d) for d in deals]
A, Bv, cost, Cc = (np.array([r[i] for r in R]) for i in range(4))
fresh = np.array([d[0] == "f" for d in deals])
g = np.random.default_rng(1)
say = []
grid = [0, 5, 10, 20, 30, 40, 60, 80, 100, 120, 140, 160, 180, 190, 200]
for name, mask in (("73 fresh hard deals", fresh), ("42 resistant primary deals", ~fresh), ("all 115", fresh | ~fresh)):
    n = int(mask.sum())
    boot = g.integers(0, n, (10000, n))
    say.append(f"\n**{name}**\n\n| best-rated starts b | formula, b of the 200 best | b best exactly | the same at equal GPU time | difference to random only, 95% interval | GPU seconds |\n|---:|---:|---:|---:|---:|---:|")
    M = Cc[mask]
    for b in grid:
        d = (M[:, b] - M[:, 0])[boot].sum(1)
        lo, hi = np.percentile(d, [2.5, 97.5])
        say.append(f"| {b} | {A[mask][:, b].sum():.1f} | {Bv[mask][:, b].sum():.1f} | {M[:, b].sum():.1f} | {(M[:, b] - M[:, 0]).sum():+.1f} ({lo:+.1f} to {hi:+.1f}) | {cost[mask][:, b].sum():.0f} |")
    for lab, Z in (("formula", A[mask]), ("exact, equal GPU time", M)):
        tot = Z.sum(0)
        k = int(tot.argmax())
        # the optimum is chosen from the same deals: choose it in the resample, judge it on the deals left out
        gain, ks = [], []
        for idx in boot[:4000]:
            left = np.ones(n, bool)
            left[idx] = False
            kk = int(Z[idx].sum(0).argmax())
            ks.append(kk)
            gain.append((Z[left, kk] - Z[left, 0]).mean() * n)
        say.append(f"\n{lab}: largest at b = {k}: {tot[k]:.1f} deals against {tot[0]:.1f} random only and {tot[T]:.1f} best only. In resamples the optimum lies at {np.percentile(ks, 2.5):.0f} to {np.percentile(ks, 97.5):.0f}; judged on the deals left out, the gain is {np.mean(gain):+.1f} (95%: {np.percentile(gain, 2.5):+.1f} to {np.percentile(gain, 97.5):+.1f}).")
text = "\n".join(say)
print(text)
open(f"{out}/mixture.md", "w").write("# Mixtures of best-rated and random starts\n\nWritten by `tools/mixture.py` from stored outcomes. **Exploratory.**\n" + text + "\n")
with open(f"{out}/mixture_per_deal.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["deal", "positions_listed", "best_pool", "best_won", "random_pool", "random_won", "worst_pool", "worst_won", "in_both_best_and_random"] + [f"p_b{b}" for b in grid])
    for i, d in enumerate(deals):
        p = {n: pools[n][d] for n in pools}
        w.writerow([d, p["random"][0][4]] + [v for n in ("best", "random", "worst") for v in (len(p[n]), sum(x[2] for x in p[n]))] + [len({x[1] for x in p["best"]} & {x[1] for x in p["random"]})] + [f"{Cc[i, b]:.4f}" for b in grid])
