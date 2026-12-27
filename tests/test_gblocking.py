"""Blocking certificates for generalized Spider (docs/blocking_theory.md): soundness against complete play, order structure against listing of all certificates, realization theorem, exact probabilities on small decks."""
import itertools
import pathlib
import random
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "python"))
from spiderlab.blocktemp import by_listing, holds, temporary  # noqa: E402
from spiderlab.blockunion import two_temporary  # noqa: E402
from spiderlab.gblocking import Game, independent, realize  # noqa: E402

g = random.Random(5)
overlap = 0

# 1. No certified small deal has an event; the first published definition fails.
n = 0
for a in ((4, 1, 2, [2, 2], 2), (4, 2, 1, [2, 2], 2), (3, 2, 2, [3, 3], 3), (5, 2, 1, [2, 1, 1], 2), (4, 2, 2, [4, 3, 3], 2)):
    G = Game(*a)
    for _ in range(3000):
        c = list(G.cards)
        g.shuffle(c)
        t = G.greatest(c)
        if t:
            n += 1
            assert G.valid(c, t) and G.event(c) is False
G = Game(4, 1, 2, [2, 2], 2)
c, t = [(4, 0), (4, 0), (1, 0), (2, 0), (3, 0), (3, 0), (1, 0), (2, 0)], [3, 3, 0, 3, 3, 3, 2, 2]
assert G.valid(c, t, old=True) and not G.valid(c, t) and G.event(c) and G.greatest(c) is None

# 2. All certificates of tiny deals: closed under maximum, greatest one found, rank sets, minima.
minima = missed = pairs = deals = 0
for a in ((3, 1, 2, [1, 1], 2), (3, 2, 1, [1, 1], 2), (3, 2, 1, [2, 2], 1), (4, 1, 2, [3, 3, 2], 0), (5, 1, 1, [2, 1], 1), (6, 1, 1, [1, 1], 2)):
    G = Game(*a)
    for _ in range(25):
        c = list(G.cards)
        g.shuffle(c)
        # numbers below the stage of a card say nothing: use 0 for them
        V = [t for t in itertools.product(*[[0, *range(G.stage[i] + 1, G.D + 2)] for i in range(G.n)]) if G.valid(c, t)]
        top = G.greatest(c)
        assert (top is None) == (not V)
        if not V:
            continue
        deals += 1
        norm = tuple(x if x > G.stage[i] else 0 for i, x in enumerate(top))
        assert norm == tuple(map(max, *V)) if len(V) > 1 else norm == V[0]
        S_ = set(V)
        for _ in range(200):
            x, y = g.choice(V), g.choice(V)
            pairs += 1
            assert tuple(map(max, x, y)) in S_
            minima += tuple(map(min, x, y)) not in S_
        B = {G.tops(c, t) for t in V}
        for S in independent(G.R):
            e, w = G.exact(c, S), G.greatest(c, S)
            assert (e is not None) == (S in B) and (w is not None) == any(set(T) <= set(S) for T in B)
            missed += S in B and G.tops(c, w) != S
assert minima and missed

# 3. Realization theorem: every admissible set, many games.
sets = 0
for R in range(2, 9):
    for U, m in ((1, 1), (2, 1), (1, 2), (4, 2), (3, 1)):
        for C in range(max(2, 2 * m), 11):
            for D in range(0, 6):
                L = R * U * m - C * D
                if L >= 2 * C - 1:
                    h = [L // C + (k < L % C) for k in range(C)]
                    G = Game(R, U, m, h, D)
                    for S in independent(R):
                        if C <= G.M * len(S) and len(S) <= C:
                            c = realize(G, S, g)
                            t = [D + 1] * G.n
                            assert sorted(c) == sorted(G.cards) and G.valid(c, t) and G.tops(c, t) == S
                            sets += 1
G = Game(13, 4, 2, [6] * 4 + [5] * 6, 5)
standard = [S for S in independent(13) if len(S) > 1]
for S in standard:
    c = realize(G, S, g)
    assert G.valid(c, [6] * 104) and G.tops(c, [6] * 104) == S
assert len(standard) == 596

# 4. Exact probabilities of locks with one temporary rank.
for R, co, h, D, r, q in ((5, 2, [2, 2], 3, 1, 3), (5, 2, [3, 3], 2, 3, 1), (7, 1, [2, 1], 2, 2, 5)):
    assert by_listing(R, co, h, D, r, q) == temporary((2 * co, co, co, co), h, D)
for R, h, D, r, q, p_ in ((7, [3, 2], 1, 1, 3, 5), (8, [4, 2], 1, 1, 3, 5), (8, [4, 2], 1, 1, 3, 4), (7, [3, 2], 1, 1, 3, 4), (8, [2, 2], 2, 6, 1, 2), (8, [3, 3], 1, 6, 1, 2)):  # overlap of two temporary ranks
    hit = total = 0
    for x in itertools.permutations(range(1, R + 1)):
        total += 1
        x = [(y, 0) for y in x]
        hit += bool(holds(x, r, q, h, D, R)) and bool(holds(x, r, p_, h, D, R))
    assert abs(hit / total - two_temporary(p_ == q + 1, 1, h, D)) < 1e-12
    overlap = max(overlap, hit)
assert overlap
print(f"generalized blocking sets: {n} certified deals without event; {deals} deals with all certificates listed, {pairs} maxima valid, {minima} minima not; {sets} + 596 rank sets realized; probabilities equal listing")
