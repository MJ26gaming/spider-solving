"""Which ranks hold the columns at the end? Final rank sets of blocking certificates. Theorems: docs/blocking_ranks.md. Conditions: spiderlab/blocking.py.
B(t) = ranks of the last locked cards of the ten columns at stage 5, kings included.
python -m spiderlab.blockranks          checks the statements of the page that can be checked by computer"""
import itertools
import math
import random
import sys

from .blocking import COL, PILE, R, STAGE, cards, largest, valid, violations

ALL = set(range(104))
SETS = [S for n in range(1, 14) for S in itertools.combinations(range(1, 14), n) if all(b - a > 1 for a, b in zip(S, S[1:]))]


def final(c, t):
    return tuple(sorted({c[max(i for i in PILE[5][k] if t[i] == 6)][0] for k in range(10)}))


def within(c, G, S):
    """The greatest certificate t <= G with B(t) contained in S, or None. G: the greatest certificate of the deal. Only stage 5 has to be looked at: locks that end with row 5 (t = 5) are allowed for every rank."""
    t = list(G)
    while True:
        for k in range(10):
            for i in reversed(PILE[5][k]):
                if t[i] == 6:
                    if c[i][0] in S:
                        break
                    t[i] = 5 if STAGE[i] < 5 else 0
            if not any(t[i] == 6 for i in PILE[0][k]):
                return None
        v = violations(c, t, 5)
        if v is None:
            return None
        if not v:
            return t
        for x in v:
            for i in x:
                t[i] = 5 if STAGE[i] < 5 else 0


def candidates(c, G):
    """Ranks that can occur in B(t) at all: some card is locked for ever, and so is every card of the next rank."""
    lock = lambda r: [G[i] == 6 for i in range(104) if c[i][0] == r]
    return [r for r in range(1, 14) if any(lock(r)) and (r == 13 or all(lock(r + 1)))]


def families(c, G=None):
    """All minimal rank sets, each with its greatest certificate."""
    G = G or largest(c, ALL)
    can = candidates(c, G)
    out = []
    for n in range(1, len(can) + 1):
        for S in itertools.combinations(can, n):
            if any(b - a == 1 for a, b in zip(S, S[1:])) or any(set(T) <= set(S) for T, _ in out):
                continue
            t = within(c, G, S)
            if t:
                assert final(c, t) == S
                out.append((S, t))
    return out


def _deal(col_layout, rows):
    return [col_layout[i % 10][i // 10] for i in range(54)] + [x for r in rows for x in r]


def text(c):
    return "".join(R[r - 1] + s for r, s in c)


def realize(S, g):
    """A deal and a certificate t with B(t) = S, for every independent S with at least two ranks."""
    A = [r for r in S if r < 13]
    H = [6] * 4 + [5] * 6
    while True:
        pool = {r: [(r, s) for s in "CDHS" for _ in range(2)] for r in range(1, 14)}
        for v in pool.values():
            g.shuffle(v)
        n = {r: 1 for r in S}
        while sum(n.values()) < 10:
            r = g.choice([r for r in S if n[r] < 8])
            n[r] += 1
        tops = [pool[r].pop() for r in S for _ in range(n[r])]
        g.shuffle(tops)
        low = [x for r in A for x in pool.pop(r + 1)]
        if len(A) <= 5:  # everything that is locked lies in the layout and is locked for ever
            rest = [x for v in pool.values() for x in v]
            g.shuffle(rest)
            under = low + [rest.pop() for _ in range(44 - len(low))]
            g.shuffle(under)
            lay, u = [], iter(under)
            for k in range(10):
                lay.append([next(u) for _ in range(H[k] - 1)] + [tops[k]])
            c = _deal(lay, [rest[10 * i:10 * i + 10] for i in range(5)])
            t = [0] * 104
            for i in range(54):
                if i // 10 == H[i % 10] - 1 or c[i][0] - 1 in A:
                    t[i] = 6
        else:  # the successor ranks fill the layout and hold it at stage 0; every stock row then covers them with ranks of S
            mine = [x for r in A if r in pool for x in pool[r]]
            other = [x for r, v in pool.items() if r not in A for x in v]
            g.shuffle(mine)
            g.shuffle(low)
            lay, u = [], iter(low[10:] + [mine.pop() for _ in range(6)])
            for k in range(10):
                x = [next(u) for _ in range(H[k] - 1)]
                g.shuffle(x)
                lay.append(x + [low[k]])
            row1 = [mine.pop() for _ in range(10)]
            rest = mine + other
            g.shuffle(rest)
            c = _deal(lay, [row1, rest[:10], rest[10:20], rest[20:30], tops])
            t = [6 if i < 54 or c[i][0] in A or i >= 94 else 0 for i in range(104)]
        if valid(c, t) and final(c, t) == S:
            return c, t


def six_needed(g):
    """A deal in which every valid certificate has the six blocked ranks A 3 5 7 9 J: six columns hold no other odd rank, and row 5 leaves a card of every rank 3, 5, ..., K on top."""
    odd, even = [1, 3, 5, 7, 9, 11, 13], [2, 4, 6, 8, 10, 12]
    H = [6] * 4 + [5] * 6
    while True:
        O = {r: [(r, s) for s in "CDHS" for _ in range(2)] for r in odd}
        E = [(r, s) for r in even for s in "CDHS" for _ in range(2)]
        for v in O.values():
            g.shuffle(v)
        g.shuffle(E)
        col = [[None] * (H[k] + 5) for k in range(10)]
        # last layout card and rows 1, 2: even; rows 3, 4, 5: odd; column k < 6 takes only the odd rank odd[k]
        for k in range(10):
            for j in (H[k] - 1, H[k], H[k] + 1):
                col[k][j] = E.pop()
        for k in range(6):
            for j in (H[k] + 2, H[k] + 3, H[k] + 4):
                col[k][j] = O[odd[k]].pop()
        rest = [x for r in odd if r < 13 for x in O[r]] + O[13]
        g.shuffle(rest)
        rest.sort(key=lambda x: x[0] != 13)
        col[6][H[6] + 4] = rest.pop(0)
        for k in range(6, 10):
            for j in (H[k] + 2, H[k] + 3, H[k] + 4):
                if col[k][j] is None:
                    col[k][j] = rest.pop(g.randrange(len(rest)))
        holes = [(k, j) for k in range(10) for j in range(H[k] - 1)]
        g.shuffle(holes)
        left = rest + E
        ok = True
        for k, j in sorted(holes, key=lambda x: x[0] >= 6):  # the six special columns first
            fit = [x for x in left if x[0] % 2 == 0 or k >= 6 or x[0] == odd[k]]
            if not fit:
                ok = False
                break
            x = g.choice([y for y in fit if y[0] % 2] or fit) if k < 6 else g.choice(fit)
            left.remove(x)
            col[k][j] = x
        if not ok:
            continue
        c = _deal([x[:H[k]] for k, x in enumerate(col)], [[col[k][H[k] + s] for k in range(10)] for s in range(5)])
        t = [6] * 104
        if valid(c, t):
            return c, t


if __name__ == "__main__":
    g = random.Random(1)
    assert len(SETS) == 609 and all(sum(len(S) == k for S in SETS) == math.comb(14 - k, k) for k in range(1, 8))
    big = [S for S in SETS if len(S) > 1]
    lost = 0
    from .ordercheck import order_rule
    for S in big:
        c, t = realize(S, g)
        assert sorted(c) == sorted((r, s) for r in range(1, 14) for s in "CDHS" for _ in range(2))
        assert valid(c, t) and final(c, t) == S
        lost += order_rule(text(c))
        if len(S) == 7:
            print("seven ranks:", text(c))
    print(len(SETS), "independent sets;", len(big), "with at least two ranks, each realized by a deal;", lost, "of these deals condemned by the order rule program too")
    c, t = six_needed(g)
    F = families(c)
    # every set of ranks, not only the candidates
    direct = [S for S in SETS if within(c, largest(c, ALL), S)]
    assert all(any(set(T) <= set(S) for T, _ in F) for S in direct)
    print("six needed:", text(c), "| minimal sets:", [" ".join(R[r - 1] for r in S) for S, _ in F], "| all sets that work:", len(direct), "| order rule:", order_rule(text(c)))
