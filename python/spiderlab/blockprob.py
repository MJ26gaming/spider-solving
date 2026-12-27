"""Exact probabilities of simple blocking families for a random deal (docs/blocking_ranks.md). python -m spiderlab.blockprob
All numbers are ratios of integers: words over card types are counted column by column."""
from collections import defaultdict
from fractions import Fraction
from itertools import product
from math import comb, factorial

LAYOUT = [6] * 4 + [5] * 6
PILES = [11] * 4 + [10] * 6


def poly(h):
    """Columns of h cards with at least one X and every Y under the last X: {(number of X, number of Y): words}."""
    p = defaultdict(int)
    for n in range(h):  # n cards under the last X, of any kind; the cards above it are of the third kind
        for x in range(n + 1):
            for y in range(n - x + 1):
                p[x + 1, y] += comb(n, x) * comb(n - x, y)
    return p


def count(heights, X, Y):
    acc = {(0, 0): 1}
    for h in heights:
        new, q = defaultdict(int), poly(h)
        for (a, b), v in acc.items():
            for (x, y), w in q.items():
                if a + x <= X and b + y <= Y:
                    new[a + x, b + y] += v * w
        acc = new
    return acc


def from_start(X=16, Y=8, heights=LAYOUT, stock=50):
    """All Y in the layout, each under the last X of its column, an X in every layout column; the stock is free."""
    good = sum(v * comb(stock, X - x) for (x, y), v in count(heights, X, Y).items() if y == Y)
    n = sum(heights) + stock
    return Fraction(good, comb(n, X) * comb(n - X, Y))


def locked_from_start(c, r):
    """The event itself, for a deal given as (rank, suit) pairs."""
    if any(x[0] == r + 1 for x in c[54:]):
        return False
    for k in range(10):
        last = max((i for i in range(k, 54, 10) if c[i][0] in (r, 13)), default=-1)
        if last < 0 or any(c[i][0] == r + 1 for i in range(k, 54, 10) if i > last):
            return False
    return True


def by_listing(X, Y, heights, stock):
    """The same probability by listing all arrangements of a small deck."""
    from itertools import combinations
    n, good, total = sum(heights) + stock, 0, 0
    col = [k for k, h in enumerate(heights) for _ in range(h)]
    for xs in combinations(range(n), X):
        for ys in combinations([i for i in range(n) if i not in xs], Y):
            total += 1
            last = {}
            for i in xs:
                if i < len(col):
                    last[col[i]] = i
            good += len(last) == len(heights) and all(i < len(col) and i < last[col[i]] for i in ys)
    return Fraction(good, total)


def at_end(X, Y):
    """With all rows dealt: an X in every column, every Y under the last X of its column."""
    return Fraction(count(PILES, X, Y)[X, Y], comb(104, X) * comb(104 - X, Y))


def pair(adjacent):
    """Both one-rank locks from the start, for blocked ranks r and q. Types: r, r+1, q, q+1, K, other; r+1 = q if adjacent."""
    T = ["r", "Y", "q", "Z", "K"] if not adjacent else ["r", "q", "Z", "K"]
    cols = {}
    for h in (5, 6):
        p = defaultdict(int)
        for w in product(range(len(T) + 1), repeat=h):
            s = [T[i] if i < len(T) else "" for i in w]
            last = lambda *a: max((j for j, x in enumerate(s) if x in a), default=-1)
            up1, up2 = last("r", "K"), last("q", "K")
            if up1 < 0 or up2 < 0 or last("q" if adjacent else "Y") > up1 or last("Z") > up2:
                continue
            p[tuple(s.count(x) for x in T)] += 1
        cols[h] = p
    # every card of rank r + 1 and q + 1 lies in the layout; the others may also lie in the stock
    acc = {(0,) * len(T): 1}
    for h in LAYOUT:
        new = defaultdict(int)
        for a, v in acc.items():
            for b, w in cols[h].items():
                k = tuple(i + j for i, j in zip(a, b))
                if max(k) <= 8:
                    new[k] += v * w
        acc = new
    good = 0
    must = [i for i, x in enumerate(T) if x in ("Y", "Z") or adjacent and x == "q"]
    for k, v in acc.items():
        if all(k[i] == 8 for i in must):
            free, ways = 50, 1
            for n in k:
                ways *= comb(free, 8 - n)
                free -= 8 - n
            good += v * ways
    total = factorial(104) // (factorial(8) ** len(T) * factorial(104 - 8 * len(T)))
    return Fraction(good, total)


if __name__ == "__main__":
    p = from_start()
    print("one blocked rank from the start, for one given rank:", float(p), "| eleven ranks, upper bound of the union:", float(11 * p))
    print("one blocked rank at the end (necessary for that family):", float(11 * at_end(16, 8)))
    print("seven ranks (six blocked) at the end, one given set:", float(at_end(56, 48)))
    near, far = pair(True), pair(False)
    print("two given locks from the start: blocked ranks r, r + 1:", float(near), "| other pairs:", float(far))
    low = 11 * p - 10 * near - 45 * far
    print("some one-rank lock from the start (Bonferroni):", float(low), "<= P <=", float(11 * p))
