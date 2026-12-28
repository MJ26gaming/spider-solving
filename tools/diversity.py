"""Why do the best-rated starts win fewer deals than random ones? From stored outcomes only. python tools/diversity.py DATADIR OUTDIR"""
import csv
import json
import sys
from math import comb

import numpy as np

data, out = sys.argv[1], sys.argv[2]
GQ = {"best": "best", "random": "bench", "worst": "worst"}
g = np.random.default_rng(1)


def load(n):
    res = {}
    for l in open(f"data/gq/{GQ[n]}.out"):
        x = json.loads(l)
        res[x["id"].split("_")[0]] = x["status"] == "SOLVED"
    lines = {l.split()[0]: l.split()[2].split(",") for l in open("data/ml/random_ranked.txt" if n == "random" else f"data/gq/{n}.txt")}
    P = {}
    for r in csv.DictReader(open(f"{data}/{n}.tsv"), delimiter="\t"):
        i, rank, size = r["id"].split("_")
        P.setdefault(i.split("#")[0], []).append(dict(r, rank=int(rank), size=int(size), won=res[i], line=lines[r["id"]]))
    return P


P = {n: load(n) for n in GQ}
deals = sorted(P["random"])


def board(x):
    a = np.zeros((10, 40), np.int16)
    for c, col in enumerate(x["board"].split("|")):
        t = col.split(":")[1]
        for i in range(0, len(t), 2):
            a[c, i // 2] = 1 + "A23456789TJQK".index(t[i]) + 13 * "CDHS".index(t[i + 1])
    return a


def under(x):
    """Last card of each column before the newest stock row was dealt. (After a row the last cards are the row, the same for every start.)"""
    return [c.split(":")[1][-4:-2] for c in x["board"].split("|")]


def pairs(v):
    """Mean over pairs of starts: shared cells of the board, shared last cards, shared first moves; and agreement of the outcome by similarity."""
    n = len(v)
    B = np.array([board(x) for x in v]).reshape(n, -1)
    cards = (B > 0).sum(1)
    cell = np.array([((B == B[i]) & (B > 0)).sum(1) for i in range(n)]) / np.maximum.outer(cards, cards)
    top = np.array([under(t) for t in v])
    last = np.array([(top == top[i]).mean(1) for i in range(n)])
    pre = np.zeros((n, n))
    for i in range(n):
        for j in range(i):
            a, b = v[i]["line"], v[j]["line"]
            k = next((q for q, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
            pre[i, j] = pre[j, i] = k
    u = np.triu_indices(n, 1)
    return cell[u], last[u], pre[u], u


ev = {}
rows = []
bins = np.linspace(0, 1, 11)
agree = np.zeros((3, 10, 3))  # pool, similarity bin: pairs, both won, sum of p^2 expected
for d in deals:
    r = {"deal": d, "listed": P["random"][d][0]["size"]}
    for k, n in enumerate(GQ):
        v = P[n][d]
        cell, last, pre, u = pairs(v)
        won = np.array([x["won"] for x in v])
        m = len(v)
        r.update({f"{n}_starts": m, f"{n}_won": int(won.sum()), f"{n}_unique": len({x["hash"] for x in v}), f"{n}_first_moves": len({x["line"][0] for x in v}), f"{n}_first5": len({tuple(x["line"][:5]) for x in v}),
                  f"{n}_shared_prefix": pre.mean(), f"{n}_cells": cell.mean(), f"{n}_nearest": 0, f"{n}_last_cards": last.mean(), f"{n}_top_sets": len({tuple(under(x)) for x in v})})
        M = np.zeros((m, m))
        M[u] = cell
        M += M.T
        r[f"{n}_nearest"] = M.max(1).mean()
        if 0 < won.sum() < m:
            p = won.sum() * (won.sum() - 1) / (m * (m - 1))
            b = np.minimum((cell * 10).astype(int), 9)
            both = won[u[0]] & won[u[1]]
            for q in range(10):
                s = b == q
                agree[k, q] += s.sum(), both[s].sum(), s.sum() * p
    rows.append(r)
with open(f"{out}/diversity_per_deal.csv", "w", newline="") as f:
    w = csv.DictWriter(f, rows[0])
    w.writeheader()
    w.writerows({k: f"{x:.4g}" if isinstance(x, float) else x for k, x in r.items()} for r in rows)
say = []
for name, sel in (("fresh, 73", "f"), ("resistant, 42", "p")):
    R = [r for r in rows if r["deal"][0] == sel]
    say.append(f"\n**{name} deals**, mean over deals\n\n| Measure | best-rated | random | worst-rated |\n|---|---:|---:|---:|")
    for lab, key in (("starts", "starts"), ("different positions", "unique"), ("different first moves", "first_moves"), ("different first five moves", "first5"), ("moves shared by two starts at the beginning", "shared_prefix"), ("cards in the same place, two starts", "cells"), ("the same, start and its nearest neighbour", "nearest"), ("same exposed card before the row, share of columns", "last_cards"), ("different sets of exposed cards before the row", "top_sets")):
        say.append(f"| {lab} | " + " | ".join(f"{np.mean([r[f'{n}_{key}'] for r in R]):.2f}" for n in GQ) + " |")
say.append("\n**Do similar starts share their fate?** Pairs of the same deal, only deals with wins and losses in the pool. Ratio of pairs that both win to what independent outcomes with the deal's own rate would give (1 = no relation).\n\n| Cards in the same place | " + " | ".join(GQ) + " |\n|---|---:|---:|---:|")
for q in range(10):
    say.append(f"| {q * 10}-{q * 10 + 10}% | " + " | ".join(f"{agree[k, q, 1] / agree[k, q, 2]:.2f} ({int(agree[k, q, 0]):,})" if agree[k, q, 2] else "-" for k in range(3)) + " |")


# The evaluation without crowding: inside the random pool, whose members are spread over all positions
def cover(v, idx):
    return any(v[i]["won"] for i in idx)


say.append("\n**Evaluation without crowding.** From the random pool alone: its k best, k random (expected) and k worst starts, against the k best of *all* positions.\n\n| k | deals won: k best of all positions | k best of the random pool | k random | k worst of the random pool |\n|---:|---:|---:|---:|---:|")
for k in (10, 20, 40, 60, 100):
    c = np.zeros((len(deals), 4))
    for i, d in enumerate(deals):
        v, b = sorted(P["random"][d], key=lambda x: x["rank"]), sorted(P["best"][d], key=lambda x: x["rank"])
        n, s = len(v), sum(x["won"] for x in v)
        c[i] = any(x["won"] for x in b[:k]), any(x["won"] for x in v[:k]), 1 - comb(n - s, min(k, n)) / comb(n, min(k, n)), any(x["won"] for x in v[-k:])
    bt = g.integers(0, len(deals), (10000, len(deals)))
    ci = lambda a, b: "%+.1f (%+.1f to %+.1f)" % ((c[:, a] - c[:, b]).sum(), *np.percentile((c[:, a] - c[:, b])[bt].sum(1), [2.5, 97.5]))
    say.append(f"| {k} | {c[:, 0].sum():.0f} | {c[:, 1].sum():.0f} | {c[:, 2].sum():.1f} | {c[:, 3].sum():.0f} |")
    say.append(f"<!-- {k}: pool best - random {ci(1, 2)}; extreme best - pool best {ci(0, 1)}; extreme best - random {ci(0, 2)} -->")


tenth = np.zeros((10, 2))
for d in deals:
    for x in P["random"][d]:
        q = min(9, x["rank"] * 10 // x["size"])
        tenth[q] += x["won"], 1
say.append("\n**Winning starts by rank** (random pool, all deals): " + ", ".join(f"{100 * a / b:.0f}%" for a, b in tenth) + f" from the best to the worst tenth. The 200 best of all positions: {100 * np.mean([x['won'] for d in deals for x in P['best'][d]]):.0f}%.")


# How well does the evaluation order the starts of one deal? AUC inside the random pool, with a permutation test
def auc(v):
    w = np.array([x["won"] for x in v])
    if not 0 < w.sum() < len(w):
        return None
    s = np.array([-x["rank"] for x in v]).argsort().argsort() + 1.0
    a = lambda z: (s[z].sum() - z.sum() * (z.sum() + 1) / 2) / (z.sum() * (~z).sum())
    x = a(w)
    sims = np.array([a(g.permutation(w)) for _ in range(1000)])
    return x, float((sims >= x).mean()), float((sims <= x).mean()), int(w.sum())


L = [(d, *z) for d in deals if (z := auc(P["random"][d]))]
q = np.array([x[1] for x in L])
weigh = np.array([x[4] for x in L])
say.append(f"\n**The evaluation deal by deal** (random pool; probability that a winning start is rated above a losing one; 0.5 = useless). {len(L)} deals with both outcomes: mean {q.mean():.2f}, quartiles {np.percentile(q, 25):.2f} / {np.percentile(q, 50):.2f} / {np.percentile(q, 75):.2f}. "
           f"Significantly helpful (p < 0.025) in {sum(x[2] < .025 for x in L)} deals, significantly misleading in {sum(x[3] < .025 for x in L)}; by chance about {len(L) * .025:.0f} each.")
B0 = [d for d in deals if not any(x["won"] for x in P["best"][d]) and any(x["won"] for x in P["random"][d])]
say.append(f"\n**The {len(B0)} deals that random starts won and the best-rated missed**\n\n| Deal | positions | random wins of 200 | AUC in the random pool | best rank of a winning random start (share of all positions) | chance of no win in 200 independent starts at the random rate |\n|---|---:|---:|---:|---:|---:|")
for d in B0:
    v = P["random"][d]
    s = sum(x["won"] for x in v)
    z = next((x for x in L if x[0] == d), None)
    say.append(f"| {d} | {v[0]['size']:,} | {s} | {z[1]:.2f} | {min(x['rank'] for x in v if x['won']) / v[0]['size']:.1%} | {(1 - s / len(v)) ** 200:.3f} |" if z else f"| {d} | {v[0]['size']:,} | {s} | | | |")
text = "\n".join(say)
print(text)
open(f"{out}/diversity.md", "w").write("# Similarity of the starts and quality of the evaluation\n\nWritten by `tools/diversity.py` from stored outcomes. **Exploratory.**\n" + text + "\n")
