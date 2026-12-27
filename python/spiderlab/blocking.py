"""Blocking sets: a short, checkable reason why no column can ever be emptied and no run completed. Theorem and proof: docs/blocking_sets.md.
python -m spiderlab.blocking DECK        prints an explanation for one deal

A certificate gives some cards x a number t[x] in 1..6: x is claimed not to move before stage t[x] (6: never). Stage s: s stock rows are dealt. L(s) = {x : t[x] > s} is the locked set of stage s."""
import itertools
import sys

R = "A23456789TJQK"
STAGE = [0] * 54 + [1 + i // 10 for i in range(50)]
COL = [i % 10 for i in range(54)] + [i % 10 for i in range(50)]
PILE = [[[i for i in range(104) if COL[i] == k and STAGE[i] <= s] for k in range(10)] for s in range(6)]


def cards(deck):
    return [(R.index(deck[i]) + 1, deck[i + 1]) for i in range(0, 208, 2)]


def violations(c, t, s, core=False):
    """Units that the certificate does not exclude at stage s, as lists of locked cards; None if a run or an empty column is not excluded.
    core: only the lock itself is of interest; columns without a locked card and completed runs are let pass."""
    free = {c[i] for i in range(104) if STAGE[i] <= s and t[i] <= s}  # (rank, suit) that might be anywhere
    tops = {}
    for k in range(10):
        lock = [i for i in PILE[s][k] if t[i] > s]
        if not lock or lock[0] >= 54:
            if core:
                continue
            return None  # condition 1
        tops[k] = lock[-1]
    if not core and any(all((r, u) in free for r in range(1, 14)) for u in "CDHS"):
        return None  # condition 3, run of cards that are not locked
    freeranks = {r for r, _ in free}
    out = []
    # an unlocked column may always show anything: its cards are free already
    for k in tops:
        pile = [i for i in PILE[s][k] if t[i] > s]  # neighbouring locked cards: what lies between them may have left before a row was dealt
        j = len(pile) - 1
        base = j
        while True:
            r, u = c[pile[base]]
            if r == 13:
                if not core and all((q, u) in free for q in range(1, c[tops[k]][0])):
                    return None  # condition 3, run on a king that lies here
                break
            if r + 1 in freeranks or any(c[tops[m]][0] == r + 1 for m in tops if m != k):
                out.append(pile[base:j + 1])
                break
            if not base or pile[base] < 54:
                break  # layout cards leave one at a time (order rule)
            q, v = c[pile[base - 1]]
            if v != u or q <= r or any((g, u) not in free for g in range(r + 1, q)):
                break
            base -= 1
    return out


def valid(c, t):
    return all(violations(c, t, s) == [] for s in range(6))


def largest(c, allowed, core=False):
    """The largest certificate whose locked cards all have their index in allowed, or None."""
    t = [6 if i in allowed else 0 for i in range(104)]
    for s in range(6):
        while True:
            v = violations(c, t, s, core)
            if v is None:
                return None
            if not v:
                break
            for x in v:
                for i in x:
                    t[i] = s
    return t


def ranks_needed(c, most=13):
    """Smallest sets of ranks whose cards, together with the kings, form a certificate: (ranks, t). Kings can never move before an event, so they come for free."""
    full = largest(c, set(range(104)))
    if full is None:
        return None
    can = sorted({c[i][0] for i in range(104) if full[i] == 6} - {13})
    for n in range(0, most + 1):
        good = []
        for S in itertools.combinations(can, n):
            t = largest(c, {i for i in range(104) if (c[i][0] in S or c[i][0] == 13) and full[i]})
            if t:
                good.append((S, t))
        if good:
            return good
    return None


def cores(c):
    """Pairs of neighbouring ranks (r, r + 1) that lock each other with no help but the kings (what lies under a king stays there): no card of either ever moves before an event."""
    out = []
    for r in range(1, 13):
        t = largest(c, {i for i in range(104) if c[i][0] in (r, r + 1, 13)}, True)
        if all(t[i] == 6 for i in range(104) if c[i][0] in (r, r + 1)):
            out.append((r, len({COL[i] for i in range(54) if t[i] == 6})))
    return out


def shrink(c, t):
    """Drops cards that are not needed, later stages first. The result is a smallest certificate only in the sense that no single card can be dropped."""
    t = list(t)
    for i in sorted(range(104), key=lambda i: (t[i] == 6, STAGE[i] == 0, i)):
        if t[i]:
            old, t[i] = t[i], 0
            if not valid(c, t):
                t[i] = old
    return t


def family(c, t):
    """How the largest certificate t works at the end. blocked: ranks other than K of the last locked card of some column; none of these cards can move.
    late: locks that hold only for some rows are needed; own: some card stays only because the open cards of the next rank lie in its own column."""
    tops = [max(i for i in PILE[5][k] if t[i] == 6) for k in range(10)]
    q = sorted({c[i][0] for i in tops} - {13})
    ranks = set(q) | {r + 1 for r in q} | {13}
    late = largest(c, {i for i in range(104) if c[i][0] in ranks and t[i] == 6}) is None or not valid(c, [6 if x == 6 and c[i][0] in ranks else 0 for i, x in enumerate(t)])
    own = any(t[i] < 6 or i in tops for r in q for i in range(104) if c[i][0] == r + 1)
    return dict(blocked="".join(R[r - 1] for r in q), kings=sum(c[i][0] == 13 for i in tops), late=late, own=own)


def explain(deck):
    """Text for a person: every sentence can be checked by looking at the cards."""
    c = cards(deck)
    t = largest(c, set(range(104)))
    if t is None:
        return "no blocking set: this argument says nothing about the deal"
    t = shrink(c, t)
    assert valid(c, t)
    name = lambda i: R[c[i][0] - 1] + c[i][1].lower()
    said = []
    L = ["Claim: no column can ever be emptied and no run completed, so the deal cannot be won.",
         "Suppose otherwise and look at the first moment at which a card marked [ ] moves, a column becomes empty or a run is completed. Until then every marked card lies where it was dealt.",
         "Columns with all five stock rows (| ends the layout; [x] never moves; (x:n) does not move before stock row n):"]
    for k in range(10):
        txt = [("[" + name(i) + "]" if t[i] == 6 else f"({name(i)}:{t[i]})" if t[i] else name(i)) + (" |" if i < 54 and i + 10 >= 54 else "") for i in PILE[5][k]]
        L.append(f"  {k}: " + " ".join(txt))
    for s in range(6):
        lock = {k: [i for i in PILE[s][k] if t[i] > s][-1] for k in range(10)}
        by = {}
        for k, i in lock.items():
            by.setdefault(c[i][0], []).append(k)
        L_ = []
        for r in sorted(by, reverse=True):
            cols = ", ".join(f"{name(lock[k])} ({k})" for k in by[r])
            if r == 13:
                L_.append(f"  {cols}: a king moves only to an empty column.")
                continue
            up = [i for i in range(104) if c[i][0] == r + 1]
            under = [f"{name(i)} ({COL[i]}) under {name(lock[COL[i]])}" for i in up if STAGE[i] <= s and lock[COL[i]] > i]
            own = [f"{name(i)} ({COL[i]})" for i in up if STAGE[i] <= s and lock[COL[i]] == i]
            stock = sum(STAGE[i] > s for i in up)
            L_.append(f"  {cols}: needs an open {R[r]}. " + "; ".join(under) + (f"; {stock} still in the stock" if stock else "") + (f"; {', '.join(own)} is open, but only in the same column" if own else "") + ".")
        if said and said[-1][1] == L_:
            said[-1][0].append(s)
        else:
            said.append(([s], L_))
    for q, x in said:
        L.append(("Before the first stock row" if q == [0] else f"From the start to stock row {q[-1]}" if not q[0] else f"After stock row {q[0]}" if len(q) == 1 else f"After stock rows {q[0]} to {q[-1]}") + ", the last marked card of each column stays:")
        L += x
    L.append("Every other marked card lies under one of these and could leave only together with it. Face-down cards leave one at a time, and the program has checked that no suited sequence of face-up cards helps.")
    L.append("A run needs a card of every rank. " + " ".join(f"{u.lower()}: " + next((f"both {R[r - 1]} are marked" for r in range(1, 14) if all(t[i] == 6 for i in range(104) if c[i] == (r, u))), "?") + "." for u in "CDHS"))
    return "\n".join(L)


if __name__ == "__main__":
    print(explain(sys.argv[1]))
