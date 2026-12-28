"""Diversity-aware choice of starts, tried on stored outcomes: candidates are the 200 best-rated and the 200 random starts of each deal. python tools/pickoffline.py DATADIR"""
import sys

import numpy as np

sys.argv = [sys.argv[0], sys.argv[1], "/tmp"]
src = open("tools/diversity.py").read()
exec(src[:src.index("\nev = {}")])
LAM = [0, .25, .5, 1, 2, 4, 8, 1e9]
KS = (20, 40, 80)
hit = np.zeros((len(deals), len(LAM), len(KS)))
near = np.zeros((len(deals), len(LAM)))
for i, d in enumerate(deals):
    seen, v = set(), []
    for x in P["best"][d] + P["random"][d]:
        if x["hash"] not in seen:
            seen.add(x["hash"])
            v.append(x)
    B = np.array([board(x) for x in v]).reshape(len(v), -1)
    n = (B > 0).sum(1)
    q = np.array([1 - x["rank"] / x["size"] for x in v])
    won = np.array([x["won"] for x in v])
    for a, lam in enumerate(LAM):
        dist, left, got = np.ones(len(v)), np.ones(len(v), bool), []
        for k in range(min(max(KS), len(v))):
            u = np.where(left, q + lam * dist if lam < 1e8 else dist, -1)
            j = int(u.argmax())
            got.append(j)
            left[j] = False
            dist = np.minimum(dist, 1 - ((B == B[j]) & (B > 0)).sum(1) / np.maximum(n, n[j]))
        for b, k in enumerate(KS):
            hit[i, a, b] = won[got[:k]].any()
f = np.array([d[0] == "f" for d in deals])
print("| weight of the distance | " + " | ".join(f"k = {k}: fresh / resistant / all" for k in KS) + " |\n|---:|" + "---:|" * len(KS))
for a, lam in enumerate(LAM):
    print(f"| {lam:g} | " + " | ".join(f"{hit[f, a, b].sum():.0f} / {hit[~f, a, b].sum():.0f} / {hit[:, a, b].sum():.0f}" for b in range(len(KS))) + " |")
