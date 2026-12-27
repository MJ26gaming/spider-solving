"""Exact probability of rank locks that need one temporary rank (docs/blocking_theory.md, section 7). python -m spiderlab.blocktemp
Types: X = rank r or king, Y = rank r + 1, q = temporary rank, W = rank q + 1, 0 = the rest. With two temporary ranks also p and V = rank p + 1.
A layout column is good if it has an X and all its Y lie under the last X. Otherwise it is bad: q holds it until an X falls on it."""
from collections import defaultdict
from fractions import Fraction
from itertools import combinations, product
from math import comb as _comb

LAYOUT = [6] * 4 + [5] * 6
PAIRS = [(r, q) for r in range(1, 12) for q in range(1, 12) if abs(r - q) > 1]


def comb(n, k):
    return _comb(n, k) if 0 <= k <= n else 0


def last(s, a):
    return max((j for j, x in enumerate(s) if x in a), default=-1)


def held(s, q, w):
    """Does a card of type X or q lie over all Y and all of type w?"""
    p = last(s, "X" + q)
    return p >= 0 and last(s, "Y" + w) < p


def layout_poly(h, types, pairs):
    """{(bad, number of each type): words} for the columns of h cards that every pair (q, w) of temporary types holds."""
    p = defaultdict(int)
    for s in product(types + "0", repeat=h):
        if all(held(s, q, w) for q, w in pairs):
            p[(int(last(s, "X") <= last(s, "Y")), *(s.count(a) for a in types))] += 1
    return p


def multiply(heights, polys, limit):
    acc = {(0,) * (1 + len(limit)): 1}
    for h in heights:
        new = defaultdict(int)
        for a, v in acc.items():
            for b, w in polys[h].items():
                k = tuple(map(int.__add__, a, b))
                if all(map(int.__le__, k[1:], limit)):
                    new[k] += v * w
        acc = new
    return acc


def rows_ways(b, x, w, m, C=10, D=5):
    """Ways to place x cards X and then w cards W in the stock so that all b bad columns have an X by row m, not all by row m - 1, and no W lies in rows 1..m-1."""
    n = 0
    for i in range(x + 1):
        for j in range(x - i + 1):
            if x - i - j > C * (D - m):
                continue
            done = sum((-1) ** k * comb(b, k) * comb((C - k) * (m - 1), i) * comb(C - k, j) for k in range(b + 1))
            early = sum((-1) ** k * comb(b, k) * comb((C - k) * (m - 1), i) for k in range(b + 1)) * comb(C, j)
            n += (done - early) * comb(C * (D - m), x - i - j) * comb(C * (D - m + 1) - (x - i), w)
    return n


def words(size, n):
    t = 1
    for m in n:
        t *= comb(size, m)
        size -= m
    return t


def temporary(n=(16, 8, 8, 8), heights=LAYOUT, D=5, also=None):
    """[P(completed by row m exactly, at least one bad column) for m = 1..D]
    also="rest", "q" or "W": the same together with the event that all cards of one further rank of the rest, of rank q, or of rank q + 1 lie in the layout."""
    C = len(heights)
    acc = multiply(heights, {h: layout_poly(h, "XYqW", ["qW"]) for h in set(heights)}, n)
    good = [0] * D
    for (b, x, y, q, w), v in acc.items():
        if b and y == n[1]:
            if also == "rest":  # given the places of the five types, the rest is in random order
                v *= comb(sum(heights) - x - y - q - w, n[1])
            elif also == "q" and q < n[2] or also == "W" and w < n[3]:
                continue
            for m in range(1, D + 1):
                good[m - 1] += v * ways(b, n[0] - x, n[3] - w, m, C, D) * comb(C * D - n[0] + x - n[3] + w, n[2] - q)
    size = sum(heights) + C * D
    return [Fraction(g, words(size, n) * (comb(size - sum(n), n[1]) if also == "rest" else 1)) for g in good]


_memo = {}


def ways(*a):
    if a not in _memo:
        _memo[a] = rows_ways(*a)
    return _memo[a]


def holds(c, r, q, heights=LAYOUT, D=5, R=13):
    """The event for a deal given as (rank, suit) pairs: 0 if it does not hold or no column is bad, otherwise the row that completes the lock."""
    C, L = len(heights), sum(heights)
    f = {r: "X", R: "X", r + 1: "Y", q: "q", q + 1: "W"}
    if any(x[0] == r + 1 for x in c[L:]):
        return 0
    order = [k for j in range(max(heights)) for k in range(C) if j < heights[k]]
    col = [""] * C
    for i, k in enumerate(order):
        col[k] += f.get(c[i][0], "0")
    if not all(held(s, "q", "W") for s in col):
        return 0
    bad = {k for k, s in enumerate(col) if last(s, "X") <= last(s, "Y")}
    for m in range(1, D + 1):
        if not bad:
            break
        row = c[L + C * (m - 1):L + C * m]
        bad -= {k for k in bad if row[k][0] in (r, R)}
        if not bad:
            return m
        if any(x[0] == q + 1 for x in row):
            return 0
    return 0


def certificate(c, r, q):
    """The certificate belonging to the event (standard game)."""
    m = holds(c, r, q)
    t = [0] * 104
    for k in range(10):
        lay = list(range(k, 54, 10))
        x = max((i for i in lay if c[i][0] in (r, 13)), default=-1)
        if x >= 0 and not any(c[i][0] == r + 1 for i in lay if i > x):
            top = x
        else:
            top = next(i for i in range(54 + k, 104, 10) if c[i][0] in (r, 13))
        for i in list(lay) + list(range(54 + k, 104, 10)):
            if i <= top:
                t[i] = 6
        w = max((i for i in lay if c[i][0] in (r, 13, q)), default=-1)
        for i in lay:
            if i <= w and not t[i]:
                t[i] = m
        for i in range(54 + k, 104, 10):  # stock cards under the final X are only claimed once it lies on them
            if i < top:
                t[i] = 0
        for i in lay:
            if i > w:
                t[i] = 0
    return t


def by_listing(R, copies, heights, D, r, q):
    """The same probabilities by listing all arrangements of a small deck."""
    from .gblocking import multiset_perms
    n, good = 0, [0] * (D + 1)
    for p in multiset_perms([x for x in range(1, R + 1) for _ in range(copies)]):
        n += 1
        good[holds([(x, 0) for x in p], r, q, heights, D, R)] += 1
    return [Fraction(g, n) for g in good[1:]]


if __name__ == "__main__":
    t = temporary()
    print("one pair (r, q), completed by row 1..5:", [float(x) for x in t], "sum", float(sum(t)), "| all", len(PAIRS), "pairs:", float(len(PAIRS) * sum(t)))
