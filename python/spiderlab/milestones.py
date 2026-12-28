"""Reachability matrix for a list of deals. python -m spiderlab.milestones DEALS.txt OUT_DIR SOURCE...

SOURCE files hold lines "id[#n] MILESTONE moves" (tools/miles) or "LINE id moves" (archive searches). Every line is replayed here, by a program that shares no code with the searches, and
credited with all milestones it passes; the shortest witness of each is stored in OUT_DIR/witnesses.csv. The matrix knows four entries:
a witness exists (its number of moves); "seen": an earlier search recorded the milestone as a statistic but kept no line, so nobody can replay it; proven unreachable; unknown.
The statistics come from OBSERVED (CSV with the columns most_empty_columns_seen and most_runs_seen), given as --observed=FILE."""
import csv
import os
import glob
import pathlib
import sys

from .verify import R

V = {c: i + 1 for i, c in enumerate(R)}
MILES = ["E1", "E2", "E3", "R1", "R2", "X", "S", "W"]
TITLE = {"E1": "First empty column", "E2": "Two empty at once", "E3": "Three empty at once", "R1": "First run completed", "R2": "Two runs completed", "X": "All cards face up (stock used)", "S": "Stock exhausted", "W": "Win"}


def replay(deck, moves):
    """Milestones passed by a legal line: {name: number of moves}. Raises ValueError at the first illegal move."""
    c = [(V[deck[i]], deck[i + 1]) for i in range(0, 208, 2)]
    col = [c[k:54:10] for k in range(10)]
    down = [len(x) - 1 for x in col]
    dealt = runs = 0
    got = {}

    def tidy(k):
        nonlocal runs
        x = col[k]
        if len(x) - down[k] >= 13 and all(x[-1 - i] == (1 + i, x[-1][1]) for i in range(13)):
            del x[-13:]
            runs += 1
        if x and len(x) == down[k]:
            down[k] -= 1

    for n, m in enumerate(moves, 1):
        if m == "D":
            if dealt == 5 or not all(col):
                raise ValueError(f"move {n}: illegal deal")
            for k in range(10):
                col[k].append(c[54 + 10 * dealt + k])
            dealt += 1
            for k in range(10):
                tidy(k)
        else:
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            x = col[f][-q:]
            if f == t or q < 1 or q > len(col[f]) - down[f] or any(b != (a[0] - 1, a[1]) for a, b in zip(x, x[1:])) or (col[t] and col[t][-1][0] != x[0][0] + 1):
                raise ValueError(f"move {n}: illegal move {m}")
            del col[f][-q:]
            col[t] += x
            tidy(f)
            tidy(t)
        if sum(map(len, col)) + 50 - 10 * dealt + 13 * runs != 104:
            raise ValueError(f"move {n}: cards not conserved")
        e = sum(not x for x in col)
        for name, ok in (("E1", e >= 1), ("E2", e >= 2), ("E3", e >= 3), ("R1", runs >= 1), ("R2", runs >= 2), ("X", dealt == 5 and not any(down)), ("S", dealt == 5), ("W", runs == 8)):
            if ok and name not in got:
                got[name] = n
    return got


def collect(decks, sources):
    best = {i: {} for i in decks}
    lines = 0
    for f in sources:
        for l in open(f):
            w = l.split()
            if len(w) < 3 or not (w[0] == "LINE" or w[1] in ("E1", "E2", "E3", "E4", "R1", "R2", "R3", "R4", "R5", "R6", "R7", "X", "XS", "W")):
                continue
            i = (w[1] if w[0] == "LINE" else w[0]).split("#")[0]
            if i not in best:
                continue
            lines += 1
            for name, n in replay(decks[i], w[2:]).items():
                if name not in best[i] or best[i][name][0] > n:
                    best[i][name] = (n, w[2:2 + n], pathlib.Path(f).name)
    return best, lines


def observed(path):
    """Milestones that earlier searches counted, whether or not a line survives: {deal: set of names}."""
    r = {}
    for x in csv.DictReader(open(path)):
        e, n = int(x["most_empty_columns_seen"]), int(x["most_runs_seen"])
        r[x["index"]] = {f"E{k}" for k in range(1, min(e, 3) + 1)} | {f"R{k}" for k in range(1, min(n, 2) + 1)}
    return r


def main(deals, out, *sources):
    seen = {}
    for s in [s for s in sources if s.startswith("--observed=")]:
        seen = observed(s.split("=", 1)[1])
    sources = [s for s in sources if not s.startswith("--")]
    decks = dict(l.split()[:2] for l in open(deals))
    out = pathlib.Path(out)
    best, lines = collect(decks, [f for s in sources for f in sorted(glob.glob(s))])
    for i, d in decks.items():
        if replay(d, ["D"] * 5).get("S"):
            best[i]["S"] = (5, ["D"] * 5, "five deals in a row")
    with open(out / "witnesses.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["index", "milestone", "moves", "line", "found_by", "deck"])
        for i in decks:
            for m in MILES:
                if m in best[i]:
                    n, l, s = best[i][m]
                    w.writerow([i, m, n, " ".join(l), s, decks[i]])
    # lost.txt: deals proven to allow neither an empty column nor a completed run. That says nothing about X (all cards face up).
    f = out / "lost.txt"
    lost = {l.split()[0] for l in open(f) if "LOST-NO-EVENT" in l} if f.exists() else set()
    for i in lost & best.keys():
        if any(m[0] in "ERW" for m in best[i]):
            raise SystemExit(f"{i}: a line contradicts the proof")
    L = ["| Deal | " + " | ".join(TITLE[m] for m in MILES) + " |", "|---|" + "---:|" * len(MILES)]
    for i in decks:
        L.append(f"| {i} | " + " | ".join(str(best[i][m][0]) if m in best[i] else "seen" if m in seen.get(i, ()) else "proven unreachable" if i in lost and m[0] in "ERW" else "unknown" for m in MILES) + " |")
    L.append("| **replayable witness** | " + " | ".join(f"**{sum(m in best[i] for i in decks)}**" for m in MILES) + " |")
    if seen:
        T = [m for m in MILES if m[0] in "ER"]
        L.append("| **recorded by earlier searches** | " + " | ".join(f"{sum(m in seen.get(i, ()) for i in decks)}" if m in T else "" for m in MILES) + " |")
        L.append("| **either** | " + " | ".join(f"{sum(m in seen.get(i, ()) or m in best[i] for i in decks)}" if m in T else "" for m in MILES) + " |")
    if os.environ.get("SPIDER_PUBLISH_DOCS") == "1":
        (out / "matrix.md").write_text("\n".join(L) + "\n")
    print(f"{lines} lines replayed, all legal")
    print(*L[72 if len(decks) == 72 else 2:][2 if len(decks) == 72 else 0:], sep="\n")
    return best


if __name__ == "__main__":
    main(*sys.argv[1:])
