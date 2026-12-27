"""Overlaps of the events of blockprob.py and blocktemp.py, for a rigorous bound on their union. python -m spiderlab.blockunion (about a minute)
Only non-negative numbers are added and multiplied, in double precision; each result passes through fewer than 10^6 rounded operations, so its relative error is below 10^-9."""
from fractions import Fraction
from multiprocessing import Pool

import numpy as np

from .blockprob import count, from_start
from .blocktemp import LAYOUT, PAIRS, comb, last, layout_poly, temporary, ways, words


def multiply(polys, limit, start):
    """Product of the column polynomials, as an array indexed by the exponents; polys: one {exponents: words} per column."""
    acc = np.zeros([m + 1 for m in limit])
    acc[start] = 1
    for p in polys:
        new = np.zeros_like(acc)
        for e, w in p.items():
            if all(i <= m for i, m in zip(e, limit)):
                new[tuple(slice(i, None) for i in e)] += float(w) * acc[tuple(slice(0, m + 1 - i) for i, m in zip(e, limit))]
        acc = new
    return acc


def two_temporary(adjacent, copies=8, heights=LAYOUT, D=5):
    """P(T(r, q) and T(r, p)); adjacent: p = q + 1. In both cases the columns that wait for an X are the same, so both locks are completed by the same row."""
    if adjacent:
        types, pairs, barred = "XYqWV", ["qW", "WV"], (3, 4)
    else:
        types, pairs, barred = "XYqWpV", ["qW", "pV"], (3, 5)
    n = (2 * copies,) + (copies,) * (len(types) - 1)
    C, size0 = len(heights), sum(heights) + len(heights) * D
    poly = {h: layout_poly(h, types, pairs) for h in set(heights)}
    acc = multiply([poly[h] for h in heights], (C, *n), (0,) * (1 + len(n)))
    acc = np.take(acc, copies, axis=2)  # all Y in the layout
    good, weight = 0.0, {}
    for e in np.argwhere(acc):
        b, x = int(e[0]), int(e[1])
        if not b:
            continue
        rest = {j: n[j] - int(e[j]) for j in range(2, len(n))}  # the axis of type j is j, after Y has been taken out
        w = tuple(rest[j] for j in barred)
        o = tuple(rest[j] for j in rest if j not in barred)
        key = b, x, w, o
        if key not in weight:
            t = sum(ways(b, n[0] - x, sum(w), m, C, D) for m in range(1, D + 1)) * comb(sum(w), w[0])
            size = C * D - (n[0] - x) - sum(w)
            for z in o:
                t *= comb(size, z)
                size -= z
            weight[key] = float(t)
        good += acc[tuple(e)] * weight[key]
    return good / words(size0, n)


def start_and_rank():
    """P(lock of r from the start, and all cards of one further rank of the rest lie in the layout)."""
    good = sum(v * comb(50, 16 - x) * comb(54 - x - y, 8) for (x, y), v in count(LAYOUT, 16, 8).items() if y == 8)
    return Fraction(good, words(104, (16, 8)) * comb(80, 8))


def job(a):
    return a[0](a[1])


def task(k):
    if k < 2:
        return two_temporary(k == 0)
    return sum(temporary(also=(None, "rest", "q", "W")[k - 2]))


if __name__ == "__main__":
    with Pool(6) as p:
        near2, far2, T, Trest, Tq, TW = p.map(task, range(6), 1)
    E, Erest = from_start(), start_and_rank()
    M = {r: [q for a, q in PAIRS if a == r] for r in range(1, 12)}
    near = sum(q + 1 in M[r] for r, q in PAIRS)
    every = sum(len(v) * (len(v) - 1) // 2 for v in M.values())
    S1, S2 = 11 * E + len(PAIRS) * T, near * near2 + (every - near) * far2
    # different r < s: A(s) needs all cards of rank s + 1 in the layout; s + 1 is not r, r + 1 or K
    cross = sum(Erest + sum(Tq if s + 1 == q else TW if s == q else Trest for q in M[r]) for r in M for s in M if s > r)
    print(f"one rank r: from the start {float(E):.9g}; with one temporary rank q, one pair {float(T):.9g}")
    print(f"P(T(r,q) and T(r,p)): p = q + 1: {near2:.6g} ({near} times); otherwise {far2:.6g} ({every - near} times)")
    print(f"with all cards of a further rank in the layout: E {float(Erest):.4g}; T {float(Trest):.4g}, rank q {float(Tq):.4g}, rank q + 1 {float(TW):.4g}")
    print(f"sum of all events {float(S1):.6g}; overlaps for the same r {S2:.6g}; for different r at most {float(cross):.6g}")
    print(f"lower bound {float(S1) - S2 - float(cross):.6g}, upper bound {float(S1) - 2 * S2 / 9:.6g}")
