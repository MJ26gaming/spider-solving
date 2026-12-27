"""Third, separately written checker for solutions (Python) plus the structural loss certificate."""
import hashlib

R = "A23456789TJQK"


def generate(dataset, index):
    """Reimplementation of the documented generator, used to cross-check the C++ one."""
    def words():
        b = 0
        while True:
            h = hashlib.sha256(f"spider-research/sha256ctr-fy-v1/{dataset}/{index}/{b}".encode()).digest()
            yield from (int.from_bytes(h[i:i + 8], "big") for i in range(0, 32, 8))
            b += 1
    w = words()
    d = [R[i % 13] + "CDHS"[i // 13 % 4] for i in range(104)]
    for i in range(103, 0, -1):
        n = i + 1
        limit = 2**64 - 2**64 % n
        while (x := next(w)) >= limit:
            pass
        d[i], d[x % n] = d[x % n], d[i]
    return "".join(d)


def verify(deck, solution):
    """Return None if the line wins, otherwise a description of the first problem."""
    c = [deck[i:i + 2] for i in range(0, 208, 2)]
    if len(deck) != 208 or sorted(c) != sorted(2 * [r + s for r in R for s in "CDHS"]):
        return "not two decks"
    down = [[c[i] for i in range(k, 54, 10)] for k in range(10)]
    up = [[x.pop()] for x in down]
    rows, gone = [c[i:i + 10] for i in range(54, 104, 10)], 0

    def is_run(x):
        return len({k[1] for k in x}) == 1 and "".join(k[0] for k in x) in R[::-1]

    def tidy(k):
        nonlocal gone
        if len(up[k]) >= 13 and is_run(up[k][-13:]):
            del up[k][-13:]
            gone += 1
        if not up[k] and down[k]:
            up[k].append(down[k].pop())

    for n, m in enumerate(solution.split(), 1):
        if m == "D":
            if not rows or not all(up):
                return f"move {n}: illegal deal"
            for k, card in enumerate(rows.pop(0)):
                up[k].append(card)
            for k in range(10):
                tidy(k)
            continue
        f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
        x = up[f][-q:]
        if f == t or not 1 <= q <= 13 or len(x) != q or not is_run(x):
            return f"move {n}: cards not movable"
        if up[t] and R.index(up[t][-1][0]) != R.index(x[0][0]) + 1:
            return f"move {n}: bad destination"
        del up[f][-q:]
        up[t] += x
        tidy(f)
        tidy(t)
    return None if gone == 8 and not any(up) and not any(down) and not rows else f"only {gone} sequences"


def structural_loss(deck, cols=10, tableau=54, king=13):
    """Naive recomputation of the fixpoint in docs/proofs.md. True means provably unwinnable.

    The size parameters exist so that tests can compare it with brute force on reduced games."""
    n = len(deck) // 2
    c = [(R.index(deck[i]) + 1, deck[i + 1]) for i in range(0, 2 * n, 2)]
    column = [i % cols if i < tableau else (i - tableau) % cols for i in range(n)]
    moved = set()

    def tail(i, above):
        """Ranks a suited run based on unmoved card i must take from movable cards, or None if impossible."""
        chain = [i] + [j for j in above[i] if j not in moved]
        gaps = set()
        for a, b in zip(chain, chain[1:]):
            if c[a][1] != c[b][1] or c[b][0] >= c[a][0] or (b < tableau and c[b][0] != c[a][0] - 1):
                return None
            gaps |= set(range(c[b][0] + 1, c[a][0]))
        return gaps, set(range(1, c[chain[-1]][0]))

    def mobile(suit):
        return {c[j][0] for j in moved if c[j][1] == suit}

    for size in range(tableau, n + 1, cols):
        above = {i: [j for j in range(i + 1, size) if column[j] == column[i]] for i in range(size)}
        while True:
            reach = {c[i][0] for i in range(size) if i in moved or all(j in moved for j in above[i])}
            new = set()
            for i in set(range(size)) - moved:
                t = tail(i, above)
                if t and t[0] <= mobile(c[i][1]) and c[i][0] + 1 in reach:
                    new |= {i, *above[i]}
            if new <= moved:
                break
            moved |= new
        if any(all(i in moved for i in range(size) if column[i] == k) for k in range(cols)):
            return False
        for i in range(size):
            if c[i][0] == king and i not in moved:
                t = tail(i, above)
                if t and t[0] | t[1] <= mobile(c[i][1]):
                    return False
    return True
