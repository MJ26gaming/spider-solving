"""Blocking certificates for generalized Spider, written from docs/blocking_theory.md and independent of blocking.py.
Game: R ranks (R is the king), U suits, m copies of every card (M = U m copies of each rank), layout columns of the given heights, D stock rows.
A deal is a list of (rank, suit): layout row by row, then the stock rows. Stage D is the last."""
import itertools


class Game:
    def __init__(self, R, U, m, heights, D):
        self.R, self.U, self.m, self.h, self.D = R, U, m, list(heights), D
        self.C, self.M = len(self.h), U * m
        assert sum(self.h) + D * self.C == R * self.M
        order = [(j, k) for j in range(max(self.h)) for k in range(self.C) if j < self.h[k]]
        self.L = len(order)
        self.col = [k for _, k in order] + list(range(self.C)) * D
        self.stage = [0] * self.L + [1 + i // self.C for i in range(D * self.C)]
        self.n = R * self.M
        self.pile = [[[i for i in range(self.n) if self.col[i] == k and self.stage[i] <= s] for k in range(self.C)] for s in range(D + 1)]
        self.cards = [(r, u) for r in range(1, R + 1) for u in range(U) for _ in range(m)]

    def bad(self, c, t, s, old=False):
        """None: a condition fails that no opening of locks repairs. Otherwise a list of units (locked cards) that must be opened; empty if stage s is fine.
        Neighbours in a unit are neighbouring LOCKED cards. old: neighbouring pile cards, the first published definition, which is unsound."""
        free = {c[i] for i in range(self.n) if self.stage[i] <= s and t[i] <= s}
        ranks = {r for r, _ in free}
        locks = [[i for i in self.pile[s][k] if t[i] > s] for k in range(self.C)]
        if any(not x or self.stage[x[0]] for x in locks) or any(all((r, u) in free for r in range(1, self.R + 1)) for u in range(self.U)):
            return None
        out = []
        for k in range(self.C):
            p = self.pile[s][k] if old else locks[k]
            top = z = p.index(locks[k][-1])
            while z >= 0:
                r, u = c[p[z]]
                if z < top:
                    y = p[z + 1]
                    if not self.stage[y] or c[y][1] != u or c[y][0] >= r or any((g, u) not in free for g in range(c[y][0] + 1, r)):
                        break
                if r == self.R:
                    if all((g, u) in free for g in range(1, c[p[top]][0])):
                        return None
                    break
                if r + 1 in ranks or any(c[locks[j][-1]][0] == r + 1 for j in range(self.C) if j != k):
                    out.append([i for i in p[z:top + 1] if t[i] > s])
                    break
                z -= 1
        return out

    def valid(self, c, t, old=False):
        return all(self.bad(c, t, s, old) == [] for s in range(self.D + 1))

    def tops(self, c, t, s=None):
        s = self.D if s is None else s
        return tuple(sorted({c[max(i for i in self.pile[s][k] if t[i] > s)][0] for k in range(self.C)}))

    def greatest(self, c, S=None, start=None, old=False):
        """Greatest valid certificate below start (default: all locked) whose final rank set lies in S (default: any), or None.
        S may also be a list with one set per column."""
        cols = S if isinstance(S, list) else [S] * self.C
        t = list(start) if start else [self.D + 1] * self.n
        for s in range(self.D + 1):
            while True:
                if s == self.D and S is not None:
                    for k in range(self.C):
                        for i in reversed(self.pile[s][k]):
                            if t[i] > s:
                                if c[i][0] in cols[k]:
                                    break
                                t[i] = s
                v = self.bad(c, t, s, old)
                if v is None:
                    return None
                if not v:
                    break
                for x in v:
                    for i in x:
                        t[i] = s
        return t


    def exact(self, c, S):
        """A certificate whose final rank set is exactly S, or None: some column must end in each rank (docs/blocking_theory.md)."""
        g = self.greatest(c, S)
        if g is None or self.tops(c, g) == tuple(S):
            return g
        for ks in itertools.permutations(range(self.C), len(S)):
            cols = [set(S)] * self.C
            for r, k in zip(S, ks):
                cols[k] = {r}
            t = self.greatest(c, cols, g)
            if t:
                return t
        return None

    def event(self, c, limit=10**6):
        """Complete play up to the first event: True if a column can be emptied or a run completed, False if not, None if the limit is hit."""
        cols = tuple(tuple(c[i] for i in self.pile[0][k]) for k in range(self.C))
        todo, seen = [(0, cols, tuple(h - 1 for h in self.h))], set()
        while todo:
            p = todo.pop()
            if p in seen:
                continue
            seen.add(p)
            if len(seen) > limit:
                return None
            s, cols, down = p
            if s < self.D:
                row = [c[self.L + s * self.C + k] for k in range(self.C)]
                q = tuple(x + (y,) for x, y in zip(cols, row))
                if any(self.run(x, d) for x, d in zip(q, down)):
                    return True
                todo.append((s + 1, q, down))
            for a in range(self.C):
                x, i = cols[a], len(cols[a]) - 1
                while True:
                    for b in range(self.C):
                        if b != a and cols[b][-1][0] == x[i][0] + 1:
                            if i == 0:
                                return True
                            q, d = list(cols), list(down)
                            q[b] += x[i:]
                            q[a] = x[:i]
                            if self.run(q[b], d[b]):
                                return True
                            d[a] = min(d[a], i - 1)
                            todo.append((s, tuple(q), tuple(d)))
                    if i - 1 < down[a] or x[i - 1] != (x[i][0] + 1, x[i][1]):
                        break
                    i -= 1
        return False

    def run(self, x, down):
        return len(x) - down >= self.R and all(x[-1 - j] == (1 + j, x[-1][1]) for j in range(self.R))


def independent(R):
    return [S for n in range(1, R + 1) for S in itertools.combinations(range(1, R + 1), n) if all(b - a > 1 for a, b in zip(S, S[1:]))]


def multiset_perms(items):
    items = sorted(items)
    n = len(items)
    yield tuple(items)
    while True:
        i = n - 2
        while i >= 0 and items[i] >= items[i + 1]:
            i -= 1
        if i < 0:
            return
        j = n - 1
        while items[j] <= items[i]:
            j -= 1
        items[i], items[j] = items[j], items[i]
        items[i + 1:] = items[:i:-1]
        yield tuple(items)


def realize(G, S, g):
    """The construction of the realization theorem (docs/blocking_theory.md, theorem 2): a deal in which no move but dealing is ever possible, and whose last row has rank set S. Needs L >= 2C - 1 and C >= 2m."""
    pool = {r: [x for x in G.cards if x[0] == r] for r in range(1, G.R + 1)}
    for v in pool.values():
        g.shuffle(v)
    lastrow = [pool[r].pop() for r in S]
    while len(lastrow) < G.C:
        lastrow.append(pool[g.choice([r for r in S if pool[r]])].pop())
    rows = []
    for parity in (1, 0):
        v = [x for r in pool if r % 2 == parity for x in pool[r]]
        g.shuffle(v)
        while len(v) >= G.C and len(rows) < G.D:
            rows.append([v.pop() for _ in range(G.C)])
        for r in pool:
            if r % 2 == parity:
                pool[r] = [x for x in v if x[0] == r]
    assert len(rows) == G.D
    rows.append(lastrow)
    inner = [x for v in pool.values() for x in v]
    g.shuffle(inner)
    placed = [rows[0]]
    for row in rows[1:]:  # no card on the next higher one of its suit: a matching, which exists because C >= 2m
        at = [None] * G.C

        def place(i, seen):
            for k in range(G.C):
                if k not in seen and placed[-1][k] != (row[i][0] + 1, row[i][1]):
                    seen.add(k)
                    if at[k] is None or place(at[k], seen):
                        at[k] = i
                        return True
            return False

        for i in range(G.C):
            assert place(i, set())
        placed.append([row[i] for i in at])
    lay, it = [], iter(inner)
    for i in range(G.L):
        k = G.col[i]
        lay.append(placed[0][k] if i == G.pile[0][k][-1] else next(it))
    return lay + [x for row in placed[1:] for x in row]
