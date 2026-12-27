"""Independent check of a loss proof by enumeration (tools/enumerate.cpp). python -m spiderlab.checkloss DECK [workers]

Shares no code with the C++ programs. It walks every position reachable by legal play until a column is emptied or a run is completed (an "event"), one stock stage at a time, and
drops a position only if `stuck` proves that no event can follow. If it runs out of positions without meeting an event, no event is ever possible and the deal is lost.
A position is a tuple of ten byte strings; a card is 16 * suit + rank. Which cards lie face down is a function of the position: before the first
event cards can only be turned up, never down, so it is carried along as ten counts."""
import sys
import time
from concurrent.futures import ProcessPoolExecutor

RANKS = "A23456789TJQK"
ALL = range(10)


def parse(deck):
    c = [16 * "CDHS".index(deck[i + 1]) + RANKS.index(deck[i]) + 1 for i in range(0, 208, 2)]
    return [bytes(c[k:54:10]) for k in ALL], [bytes(c[i:i + 10]) for i in range(54, 104, 10)]


def stuck(cols, rows):
    """The structural certificate of docs/proofs.md for a position: grow the set of cards that might ever move; True if that never frees a column or a king's run.

    Per column `keep` lists the cards that have not been released, bottom first, as (card, from_stock)."""
    keep = [[(x, False) for x in c] for c in cols]
    free = set()  # cards (by value) that may be anywhere
    ranks = set()
    for stage in range(len(rows) + 1):
        if stage:
            for k in ALL:
                keep[k].append((rows[stage - 1][k], True))
        grew = True
        while grew:
            grew = False
            landing = ranks | {k[-1][0] & 15 for k in keep if k}
            for col in keep:
                # longest stretch at the end of the column that could travel as one suited run
                best = None
                for i in range(len(col) - 1, -1, -1):
                    x, _ = col[i]
                    if i + 1 < len(col):
                        y, dealt = col[i + 1]
                        if x >> 4 != y >> 4 or not y < x or (y != x - 1 and (not dealt or any(z not in free for z in range(y + 1, x)))):
                            break
                    if x & 15 == 13:
                        if all(z in free for z in range(x - 12, col[-1][0])):
                            return False
                        break
                    if (x & 15) + 1 in landing:
                        best = i
                if best is not None:
                    for x, _ in col[best:]:
                        free.add(x)
                        ranks.add(x & 15)
                    del col[best:]
                    grew = True
        if not all(keep):
            return False
    return True


def successors(pos, down):
    """(columns, face-down counts, event) after every legal move that is not a stock deal."""
    for f in ALL:
        c = pos[f]
        n = 1
        while True:
            head = c[-n]
            for t in ALL:
                if t != f and (pos[t][-1] & 15) == (head & 15) + 1:
                    a, b = c[:-n], pos[t] + c[-n:]
                    event = not a or run_done(b, down[t])
                    q = list(pos)
                    q[f], q[t] = a, b
                    d = down
                    if a and len(a) == down[f]:
                        d = down[:f] + (down[f] - 1,) + down[f + 1:]
                    yield tuple(q), d, event
            if n == len(c) - down[f] or c[-n - 1] != head + 1:
                break
            n += 1


def run_done(c, down):
    return len(c) - down >= 13 and c[-1] & 15 == 1 and all(c[-i - 1] == c[-1] + i for i in range(13))


def work(args):
    batch, rows = args
    here, later, event = [], [], False
    for pos, down in batch:
        if rows:
            q = tuple(p + rows[0][k:k + 1] for k, p in enumerate(pos))
            event |= any(run_done(q[k], down[k]) for k in ALL)
            if not stuck(q, rows[1:]):
                later.append((q, down))
        for q, d, e in successors(pos, down):
            event |= e
            here.append((q, d))
    return here, later, event


def cut(args):
    batch, rows = args
    return [s for s in batch if not stuck(s[0], rows)]


def close(args):
    """Whole closure of a few starting positions, kept inside one process. Positions shared between batches are simply walked twice."""
    batch, rows = args
    seen, todo, later = set(batch), list(batch), set()
    while todo:
        here, nxt, event = work((todo, rows))
        if event:
            return len(seen), later, True
        later.update(nxt)
        fresh = set(here) - seen
        seen |= fresh
        todo = [s for s in fresh if not stuck(s[0], rows)]
    return len(seen), later, False


def check(deck, workers=1, log=print):
    cols, rows = parse(deck)
    layer = {(tuple(cols), tuple(len(c) - 1 for c in cols))}
    total = 0
    with ProcessPoolExecutor(workers) as ex:
        for stage in range(6):
            t, left = time.time(), rows[stage:]
            if len(layer) > 1000:  # large stages: small memory, spread over the workers
                order, nxt, met = sorted(layer), set(), 0  # neighbours in this order often share positions
                for size, later, event in ex.map(close, ((order[i:i + 40], left) for i in range(0, len(order), 40))):
                    if event:
                        return f"EVENT possible at stage {stage}"
                    met += size
                    nxt |= later
                total += met
                log(f"  stage {stage}: start {len(layer)}, positions met {met} (some twice), kept after the next stock deal {len(nxt)}, {time.time() - t:.1f} s", flush=True)
                layer = nxt
                if not layer:
                    return f"LOST, {total} positions met"
                continue
            seen, todo, nxt = set(layer), list(layer), set()
            split = lambda v: ((v[i:i + 500], left) for i in range(0, len(v), 500))
            while todo:
                fresh = set()
                for here, later, event in ex.map(work, split(todo)):
                    if event:
                        return f"EVENT possible at stage {stage}"
                    nxt.update(later)
                    fresh.update(here)
                fresh -= seen
                seen |= fresh  # condemned ones too, so that they are tested once
                todo = [s for part in ex.map(cut, split(list(fresh))) for s in part]
            total += len(seen)
            log(f"  stage {stage}: start {len(layer)}, positions met {len(seen)}, kept after the next stock deal {len(nxt)}, {time.time() - t:.1f} s", flush=True)
            layer = nxt
            if not layer:
                return f"LOST, {total} positions met"
    return "stage 5 closed without event: LOST" if not layer else "error"


if __name__ == "__main__":
    print(check(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 1))
