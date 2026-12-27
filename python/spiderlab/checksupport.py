"""Second implementation of the support rule (docs/proofs.md, "Support certificate"), for positions with the stock used up. Written from the text, simple rather than fast.

    python -m spiderlab.checksupport DECK [WORKERS] [EVERY]

Needs nothing but the deck. Lists all play up to the last stock row (checkloss.py), then condemns every position after that row with the rule. EVERY > 1 checks a sample only and says so.

The rule. An unmoved card has never been moved by the player since this position. All other cards in play are "moved". At any moment each moved card lies on a card of the next rank or on the floor of a cleared
column, one card per place. With A[r] moved cards of rank r, and U[r] columns whose last unmoved card has rank r, at least sum max(0, A[r] - A[r+1] - U[r+1]) floors are needed (every moved king needs one). Keeping a card of
rank q open takes away one place for rank q - 1. The search below allows every step that this law allows. If all runs still cannot be completed, no real line can do it either."""
import sys
from concurrent.futures import ProcessPoolExecutor

from .checkloss import parse, stuck, work


def floors_needed(A, U, open_ranks=()):
    """Floors needed so that every moved card has a place while cards of the given ranks lie open."""
    total = A[13]
    for r in range(1, 13):
        places = A[r + 1] + U[r + 1] - sum(q == r + 1 for q in open_ranks)
        total += max(0, A[r] - places)
    return total


def lost(columns):
    """True: proven that the position (stock used up; columns bottom first, cards (rank, suit 0-3)) cannot be won. False: not proven."""
    count = [[0] * 14 for _ in range(4)]
    for x in columns:
        for r, s in x:
            count[s][r] += 1
    runs = tuple(count[s][13] for s in range(4))
    root = (tuple(len(x) for x in columns), (0, 0, 0, 0))
    seen, todo = {root}, [root]
    while todo:
        h, done = todo.pop()
        if done == runs:
            return False
        act = [[count[s][r] - done[s] if r else 0 for r in range(14)] for s in range(4)]
        U = [0] * 14
        cleared = 0
        for c, x in enumerate(columns):
            for r, s in x[:h[c]]:
                act[s][r] -= 1
            if h[c]:
                U[x[h[c] - 1][0]] += 1
            else:
                cleared += 1
        A = [sum(act[s][r] for s in range(4)) for r in range(14)]
        new = []

        def after_run(suit, B, V, room, blocked):
            """Can a run of the suit leave, with `room` floors left for the others and cards of the blocked ranks open?"""
            C = [0] + [B[r] - 1 for r in range(1, 14)]
            return floors_needed(C, V, blocked) <= room

        for s in range(4):                                        # a run built entirely from moved cards; its king stood on a floor, now clear
            if all(act[s][1:]) and after_run(s, A, U, cleared - 1, ()):
                new.append((h, tuple(d + (k == s) for k, d in enumerate(done))))
        for c, x in enumerate(columns):
            if not h[c]:
                continue
            top, suit = x[h[c] - 1]
            own, B, V = act[suit][:], A[:], U[:]
            left, last = h[c], None
            while left:                                           # take off one more unmoved card: z = lowest card taken
                r, s = x[left - 1]
                if last is not None and (s != suit or r <= last or not all(own[k] for k in range(last + 1, r))):
                    break
                last = r
                left -= 1
                own[r] += 1
                B[r] += 1
                V[r] -= 1
                if left:
                    under = x[left - 1][0]
                    V[under] += 1
                    room, blocked = cleared, (under,)
                else:
                    room, blocked = cleared, ()                    # one floor more, but it must be open now
                n = h[:c] + (left,) + h[c + 1:]
                if r < 13 or room:
                    t = top
                    while True:                                   # the run ends in rank t; its last card is open
                        if floors_needed(B, V, blocked + (t,)) <= room:
                            new.append((n, done))
                            break
                        t -= 1
                        if t < 1 or not own[t]:
                            break
                if all(own[1:]):                                  # king is z, or a moved king standing on this floor
                    if r == 13:
                        ok = after_run(suit, B, V, room, blocked)
                    else:                                         # a moved king below z would mean z lies on a moved card: impossible for a card of the root position
                        ok = False
                    if ok:
                        new.append((n, tuple(d + (k == suit) for k, d in enumerate(done))))
                if r == 13:
                    break
        for q in new:
            if q not in seen:
                seen.add(q)
                todo.append(q)
    return True


def _batch(todo):
    return sum(not lost([[(x & 15, x >> 4) for x in c] for c in cols]) for cols, _ in todo), len(todo)


def check(deck, workers=1, every=1, log=print):
    """Every position up to the last stock row by plain listing (only stuck positions are dropped); every position after it by the rule."""
    cols, rows = parse(deck)
    layer = {(tuple(cols), tuple(len(c) - 1 for c in cols))}
    with ProcessPoolExecutor(workers) as ex:
        for stage in range(5):
            seen, todo, nxt = set(layer), list(layer), set()
            while todo:
                here, later, event = work((todo, rows[stage:]))
                if event:
                    return f"EVENT possible at stage {stage}: not covered by this check"
                nxt.update(later)
                fresh = set(here) - seen
                seen |= fresh
                todo = [x for x in fresh if not stuck(x[0], rows[stage:])]
            log(f"  stage {stage}: {len(layer)} starting positions, {len(seen)} met, {len(nxt)} kept after the next stock row", flush=True)
            layer = nxt
        order = sorted(layer)[::every]
        bad = done = 0
        for b, n in ex.map(_batch, (order[i:i + 8] for i in range(0, len(order), 8))):
            bad, done = bad + b, done + n
    if bad:
        return f"not proven: {bad} of {done} positions after the last row resist"
    return f"LOST: all {done} positions after the last row condemned" if every == 1 else f"sample only: all {done} of {len(layer)} condemned"


if __name__ == "__main__":
    print(check(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 1, int(sys.argv[3]) if len(sys.argv) > 3 else 1))
