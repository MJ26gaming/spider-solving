"""What do decisive mistakes have in common? Rows of tools/mistakes (one per legal move at a position of a winning line). python tools/mistake_table.py NAME=ROWS.tsv ...
Undoable moves cannot be decisive (docs/no_return.md, theorem 1), so moves are compared with moves of the same kind of reach: irreversible ones.
Comparison A: position by position, irreversible moves proved losing against irreversible moves known to keep the win. Ratio: Mantel-Haenszel odds ratio, one stratum per position.
Comparison B: the same without stock rows, so that the other features are not mixed up with the row. Intervals: 1,000 resamplings of whole deals. OPEN moves are left out: nothing is known about them.
Release: along a winning line, the row is proved losing at one position and not at the next; the move between them did something that the row must wait for."""
import collections
import random
import sys

TEXT = {"deal": "Deals a stock row", "same_suit": "Moves onto the same suit", "mixed": "Moves onto another suit", "to_empty": "Fills an empty column", "turns_card": "Turns a face-down card", "empties_column": "Empties a column",
        "completes_run": "Completes a run", "lifts_dealt": "Lifts cards off a face-up card they were dealt on", "covers_only_open": "Covers the only open card of its rank"}
STAGE = ["before row 1", "after row 1", "after row 2", "after row 3", "after row 4", "after row 5"]
RANK = "-A23456789TJQK"


def load(path):
    f = open(path)
    head = f.readline().rstrip("\n").split("\t")
    pos = collections.defaultdict(list)
    for l in f:
        x = l.rstrip("\n").split("\t")
        if len(x) == len(head):
            d = dict(zip(head, x))
            pos[d["id"], int(d["at"])].append(d)
    return pos


def ratio(cells):
    a = sum(c[0] for c in cells)
    b = sum(c[1] for c in cells)
    return a / b if b else float("inf") if a else float("nan")


def matched(use, names):
    by = collections.defaultdict(list)
    for (i, _), p in use:
        L = [d for d in p if d["verdict"] == "LOST"]
        W = [d for d in p if d["verdict"] == "WON"]
        if L and W:
            by[i].append((L, W))
    keys = sorted(by)
    print(f"{sum(map(len, by.values()))} positions of {len(keys)} deals; {sum(len(L) for v in by.values() for L, _ in v)} losing and {sum(len(W) for v in by.values() for _, W in v)} winning moves.\n")
    print("| Feature of the move | Among proved losing | Among winning | Odds ratio | 95% interval |\n|---|---:|---:|---:|---|")
    rnd = random.Random(5)
    for f in names:
        cell, A = {}, [0] * 4
        for i in keys:
            u = v = 0.0
            for L, W in by[i]:
                a = sum(d[f] != "0" for d in L)
                c = sum(d[f] != "0" for d in W)
                t = len(L) + len(W)
                u += a * (len(W) - c) / t
                v += (len(L) - a) * c / t
                A = [A[0] + a, A[1] + len(L), A[2] + c, A[3] + len(W)]
            cell[i] = (u, v)
        boot = sorted(ratio([cell[i] for i in rnd.choices(keys, k=len(keys))]) for _ in range(1000))
        print(f"| {TEXT[f]} | {A[0] / A[1]:.1%} | {A[2] / A[3]:.1%} | {ratio(cell.values()):.2f} | {boot[25]:.2f} to {boot[974]:.2f} |")


for arg in sys.argv[1:]:
    name, path = arg.split("=")
    pos = load(path)
    moves = [d for p in pos.values() for d in p]
    irr = [d for d in moves if d["undoable"] == "0"]
    assert not any(d["undoable"] == "1" and d["verdict"] == "LOST" for d in moves)
    n = collections.Counter(d["verdict"] for d in irr)
    print(f"\n## {name}\n\n{len({i for i, _ in pos})} winning lines, {len(pos)} positions, {len(moves)} legal moves, {len(irr)} of them irreversible: {n['WON']} known to keep the win, {n['LOST']} **proved to lose it**, {n['OPEN']} open.\n")
    print("| Stage | Positions | Irreversible moves | Proved losing | Open | Rows proved losing | Positions where the row is proved losing | Positions with another proved losing move | Positions with one move left: all others proved losing |\n|---|---:|---:|---:|---:|---:|---:|---:|---:|")
    for s in range(6):
        P = [p for p in pos.values() if p[0]["rows"] == str(s)]
        m = [d for p in P for d in p if d["undoable"] == "0"]
        row = sum(any(d["deal"] == "1" and d["verdict"] == "LOST" for d in p) for p in P)
        print(f"| {STAGE[s]} | {len(P)} | {len(m)} | {sum(d['verdict'] == 'LOST' for d in m)} | {sum(d['verdict'] == 'OPEN' for d in m)} | {sum(d['deal'] == '1' and d['verdict'] == 'LOST' for d in m)} | {row / max(1, len(P)):.1%} | {sum(any(d['deal'] == '0' and d['verdict'] == 'LOST' for d in p) for p in P)} | {sum(len(p) > 1 and all(d['verdict'] == 'LOST' for d in p if d['on_line'] == '0') for p in P)} |")
    kind = collections.Counter()
    for d in irr:
        if d["deal"] == "0":
            for f in ("turns_card", "lifts_dealt", "completes_run"):
                if d[f] != "0":
                    kind[f, d["verdict"]] += 1
    print("\nKinds of irreversible moves other than rows: " + "; ".join(f"{TEXT[f].lower()} {kind[f, 'LOST']} losing, {kind[f, 'WON']} winning, {kind[f, 'OPEN']} open" for f in ("turns_card", "lifts_dealt", "completes_run")) + ".")
    use = [(k, [d for d in p if d["undoable"] == "0"]) for k, p in pos.items()]
    print("\n**A. All irreversible moves.** ", end="")
    matched(use, ["deal", "to_empty", "turns_card", "lifts_dealt", "completes_run"])
    print("\n**B. Without stock rows.** ", end="")
    matched([(k, [d for d in p if d["deal"] == "0"]) for k, p in use], ["same_suit", "mixed", "to_empty", "turns_card", "completes_run", "empties_column", "covers_only_open"])
    # release of the row
    rel, base, ranks, broke = collections.Counter(), collections.Counter(), collections.Counter(), 0
    for (i, k), p in pos.items():
        own = next((d for d in p if d["on_line"] == "1"), None)
        row = next((d for d in p if d["deal"] == "1"), None)
        q = pos.get((i, k + 1))
        if not own or own["deal"] == "1" or not row or row["verdict"] != "LOST" or not q:
            continue
        nxt = next((d for d in q if d["deal"] == "1"), None)
        if nxt is None:
            continue
        to = rel if nxt["verdict"] != "LOST" else base
        to["n"] += 1
        for f in ("turns_card", "lifts_dealt", "completes_run", "to_empty", "undoable"):
            to[f] += own[f] != "0"
        if to is rel:
            ranks[RANK[int(own["leaves_rank"])]] += 1
    print(f"\n**Release of the row.** Moves of the line made while the row is proved losing: {rel['n'] + base['n']}; after {rel['n']} of them it is no longer proved losing.\n\n| The move | The {rel['n']} releasing moves | The {base['n']} others |\n|---|---:|---:|")
    for f in ("turns_card", "lifts_dealt", "completes_run", "to_empty", "undoable"):
        print(f"| {TEXT.get(f, 'Can be undone')} | {rel[f] / max(1, rel['n']):.1%} | {base[f] / max(1, base['n']):.1%} |")
    print("\nRank of the card uncovered by the releasing move (- = column emptied): " + ", ".join(f"{r} {ranks[r]}" for r in RANK))
