"""Bounds, only moves, and dependence, from rows of tools/mistakes. python tools/mistake_stats.py NAME=ROWS.tsv ...
UNKNOWN stays separate everywhere: at a position with n legal moves, l proved losing, o open, the share of losing moves lies between l/n and (l+o)/n. These are certain bounds for that position, not confidence intervals.
Averages give every deal the same weight. Intervals: 2,000 resamplings of whole deals.
Dependence: neighbouring positions of a line offer the same moves again. A segment is a stretch of the line joined by undoable moves, so all its positions lie in one component. A losing move is counted once per segment and (card count, from, to, how many)."""
import collections
import random
import sys

STAGE = ["before row 1", "after row 1", "after row 2", "after row 3", "after row 4", "after row 5"]
rnd = random.Random(11)


def boot(per):
    v = list(per.values())
    m = sum(v) / len(v)
    b = sorted(sum(rnd.choices(v, k=len(v))) / len(v) for _ in range(2000))
    return f"{m:.2%} ({b[50]:.2%} to {b[1949]:.2%})"


for arg in sys.argv[1:]:
    name, path = arg.split("=")
    f = open(path)
    head = f.readline().rstrip("\n").split("\t")
    pos = collections.defaultdict(list)
    for l in f:
        x = l.rstrip("\n").split("\t")
        if len(x) == len(head):
            d = dict(zip(head[:-1], x))
            pos[d["id"], int(d["at"])].append(d)
    seg, prev = {}, {}
    for i, k in sorted(pos):
        own = next((d for d in pos[i, k] if d["on_line"] == "1"), None)
        seg[i, k] = prev.get(i, 0)
        prev[i] = seg[i, k] + (own is None or own["undoable"] == "0")
    print(f"\n### {name}\n\nShare of losing moves, bounds averaged over deals (95% interval over deals):\n\n| Stage | Positions | All legal moves: at least | at most | Irreversible moves only: at least | at most |\n|---|---:|---|---|---|---|")
    for s in list(range(6)) + [None]:
        cols = [collections.defaultdict(list) for _ in range(4)]
        n = 0
        for (i, _), p in pos.items():
            if s is not None and p[0]["rows"] != str(s):
                continue
            n += 1
            for j, q in ((0, p), (2, [d for d in p if d["undoable"] == "0"])):
                if q:
                    a = sum(d["verdict"] == "LOST" for d in q)
                    o = sum(d["verdict"] == "OPEN" for d in q)
                    cols[j][i].append(a / len(q))
                    cols[j + 1][i].append((a + o) / len(q))
        r = [boot({i: sum(v) / len(v) for i, v in c.items()}) for c in cols]
        print(f"| {'all' if s is None else STAGE[s]} | {n} | " + " | ".join(r) + " |")
    # exactly one legal move keeps the win
    P = {k: p for k, p in pos.items() if len(p) > 1}
    sure = {k for k, p in P.items() if sum(d["verdict"] == "WON" for d in p) == 1 and all(d["verdict"] != "OPEN" for d in p)}
    two = {k for k, p in P.items() if sum(d["verdict"] == "WON" for d in p) >= 2}
    print(f"\nPositions with at least two legal moves: {len(P)}. Exactly one move keeps the win: **{len(sure)} proved** ({len({k[0] for k in sure})} deals); at least two moves keep it: {len(two)} proved; unknown: {len(P) - len(sure) - len(two)}.")
    kinds = collections.Counter()
    for k in sure:
        w = next(d for d in P[k] if d["verdict"] == "WON")
        kinds["stock row" if w["deal"] == "1" else "undoable" if w["undoable"] == "1" else "turns a card" if w["turns_card"] == "1" else "completes a run" if w["completes_run"] == "1" else "lifts dealt cards"] += 1
    nu = collections.Counter(min(2, sum(d["undoable"] == "1" for d in p)) for p in P.values())
    print(f"The one move: " + ", ".join(f"{a} {b}" for a, b in kinds.most_common()) + f". Undoable moves available at a position: none {nu[0]}, one {nu[1]}, two or more {nu[2]}.")
    # dependence
    L = [(k, d) for k, p in pos.items() for d in p if d["verdict"] == "LOST"]
    once = {(k[0], seg[k], d["move"], d["face_down"], d["runs"]) for k, d in L}
    per = collections.Counter(k[0] for k, _ in L)
    top = sum(c for _, c in per.most_common(max(1, len(per) // 10)))
    print(f"Losing moves: {len(L)} rows, {len(once)} different ones per segment, in {len({(k[0], seg[k]) for k, _ in L})} segments of {len(per)} deals. The tenth of these deals with most rows holds {top / len(L):.0%} of them.")
    # odds ratios with one vote per segment and move, deals equally weighted
    print("\n| Feature (irreversible moves, no stock rows) | Odds ratio, every row | Once per segment | Once per segment, equal weight per deal | 95% interval of the last |\n|---|---:|---:|---:|---|")
    for g, t in (("same_suit", "Same suit"), ("mixed", "Other suit"), ("to_empty", "Fills an empty column"), ("turns_card", "Turns a card"), ("covers_only_open", "Covers the only open card of its rank")):
        def cells(group):
            by = collections.defaultdict(lambda: [0.0, 0.0])
            for (i, *_), W in group.items():
                a = [v for v, y in W if y == "LOST"]
                c = [v for v, y in W if y == "WON"]
                if a and c:
                    n = len(a) + len(c)
                    by[i][0] += sum(a) * (len(c) - sum(c)) / n
                    by[i][1] += (len(a) - sum(a)) * sum(c) / n
            return by
        raw, one = collections.defaultdict(list), collections.defaultdict(dict)
        for k, p in pos.items():
            for d in p:
                if d["deal"] == "0" and d["undoable"] == "0" and d["verdict"] != "OPEN":
                    v = int(d[g] != "0")
                    raw[k].append((v, d["verdict"]))
                    one[k[0], seg[k]][d["move"], d["face_down"], d["runs"]] = (v, d["verdict"])
        A, B = cells(raw), cells({k: list(v.values()) for k, v in one.items()})
        def r(c, w=False):
            if w:
                c = [(x / (x + y), y / (x + y)) for x, y in c if x + y]
            x, y = sum(z[0] for z in c), sum(z[1] for z in c)
            return x / y if y else float("inf")
        vals = list(B.values())
        bs = sorted(r(rnd.choices(vals, k=len(vals)), True) for _ in range(2000))
        print(f"| {t} | {r(A.values()):.2f} | {r(vals):.2f} | {r(vals, True):.2f} | {bs[50]:.2f} to {bs[1949]:.2f} |")
