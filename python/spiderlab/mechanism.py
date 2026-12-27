"""Everything known about the deals the frozen run left unresolved, and what separates easy from hard deals.

python -m spiderlab.mechanism DB OUT ENUM.out BOUND.csv STRICT.txt FIRSTEMPTY.txt
ENUM.out: tools/enumerate output. BOUND.csv: index,structural,chain earliest stage for every deal (3,000 states). STRICT.txt: tools/explain output (200,000 states) for the unresolved deals.
FIRSTEMPTY.txt: tools/firstempty output."""
import collections
import csv
import pathlib
import random
import re
import sys

from . import db
from .events import scan
from .verify import structural_loss

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "audit"))
from features import RANK, features  # noqa: E402

INK, MUTED, GRID, BLUE, ORANGE, SURF = "#191919", "#666666", "#e6e6e6", "#257de0", "#d9622b", "#ffffff"


def main(path, out, enum, bound, strict, firstempty):
    out = pathlib.Path(out)
    con = db.connect(path, True)
    un = [r[0] for r in con.execute("SELECT idx FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.name='research-main' GROUP BY idx HAVING SUM(status='SOLVED')=0 ORDER BY idx")]
    deck = {i: con.execute("SELECT deck FROM deals WHERE dataset='research' AND idx=?", (i,)).fetchone()[0] for i in un}
    last = {r[0]: r for r in con.execute("SELECT idx,deepest_stage,best_done FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.name='research-main' AND stage=4")}
    low = {int(m[1]): int(m[2]) for m in re.finditer(r"^(\d+) structural-earliest=\d chain-earliest=(\d)", open(strict).read(), re.M)}
    kept, verdict = collections.defaultdict(list), {}
    for l in open(enum):
        if m := re.match(r"  (\d+) stage (\d): start \d+ kept (\d+)", l):
            kept[int(m[1])].append(m[3])
        elif m := re.match(r"(\d+) (LOST|EVENT|LIMIT) ?(\d?)", l):
            verdict[int(m[1])] = (m[2], m[3])
    seen = collections.defaultdict(lambda: {"stage": 9, "empty": 0, "hidden": 44, "runs": 0, "won": None})
    for i, name, status, note, sol, width in con.execute("SELECT a.idx,e.name,a.status,a.note,a.solution,a.width FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.kind='exploratory' AND a.dataset='research'"):
        s = seen[i]
        if m := re.search(r"first-event-stage=(-?\d+) max-empty=(\d+) least-hidden=(\d+) max-runs=(\d+)", note or ""):
            if m[1] != "-1":
                s["stage"] = min(s["stage"], int(m[1]))
            s["empty"], s["hidden"], s["runs"] = max(s["empty"], int(m[2])), min(s["hidden"], int(m[3])), max(s["runs"], int(m[4]))
        if status == "SOLVED":
            s["won"] = name
            s["stage"] = min(s["stage"], scan((i, width, deck[i], sol))[3])
            s.update(empty=max(s["empty"], 8), hidden=0, runs=8)
    for m in re.finditer(r"(?:K=\d+ )?LINE (\d+) (.*)", open(firstempty).read()):
        i = int(m[1])
        if i in deck:
            seen[i]["stage"] = min(seen[i]["stage"], m[2].split().count("D"))
            seen[i]["empty"] = max(seen[i]["empty"], 1)
    rows = []
    for i in un:
        s, f = seen[i], features(deck[i])
        v, q = verdict.get(i, ("", ""))
        lost = "structural rule" if structural_loss(deck[i]) else "enumeration to the first event" if v == "LOST" else ""
        assert not (lost and s["won"])
        if v == "EVENT":
            s["stage"] = min(s["stage"], int(q))
            s["empty"] = max(s["empty"], 1)
        lower = 6 if lost else max(low[i], int(q or 0))
        assert lower <= s["stage"] or lost
        assert not lost or s["stage"] == 9
        rows.append({"index": i, "class": f"proven lost ({lost})" if lost else f"won later ({s['won']})" if s["won"] else "open",
                     "earliest_stage_possible_proven": "never" if lost else lower, "earliest_stage_found": "" if s["stage"] == 9 else s["stage"],
                     "most_empty_columns_seen": s["empty"], "least_hidden_cards_seen": s["hidden"], "most_runs_seen": s["runs"],
                     "stock_deals_reached_by_beam": last[i][1], "beam_best_runs": last[i][2],
                     "positions_not_proven_stuck_by_stage": "/".join(kept[i]), "enumeration": f"{v} {q}".strip(),
                     **{k.replace(",", "").replace(" ", "_"): x for k, x in f.items()}, "deck": deck[i]})
    with open(out / "unresolved_deals.csv", "w", newline="") as f:
        w = csv.DictWriter(f, rows[0])
        w.writeheader()
        w.writerows(rows)
    L = ["# Deals the frozen run left unresolved", "", "| Now | Deals |", "|---|---:|"]
    L += [f"| {k} | {v} |" for k, v in collections.Counter(r["class"] for r in rows).most_common()]
    op = [r for r in rows if r["class"] == "open"]
    L += ["", f"## The {len(op)} open deals", "", "| Most empty columns at once in any search | Deals |", "|---|---:|"] + [f"| {k} | {v} |" for k, v in sorted(collections.Counter(r["most_empty_columns_seen"] for r in op).items())]
    L += ["", "| Most completed runs | Deals |", "|---|---:|"] + [f"| {k} | {v} |" for k, v in sorted(collections.Counter(r["most_runs_seen"] for r in op).items())]
    L += ["", "| Earliest stage (stock deals made) of the first event | proven bound | found |", "|---|---:|---:|"]
    a, b = collections.Counter(str(r["earliest_stage_possible_proven"]) for r in op), collections.Counter(str(r["earliest_stage_found"]) for r in op)
    L += [f"| {k} | {a[k]} | {b[k]} |" for k in "012345"] + [f"| not found | | {b['']} |"]
    # against difficulty, whole study
    bd = {int(r["index"]): int(r["chain"]) for r in csv.DictReader(open(bound))}
    grp = collections.defaultdict(list)
    for r in csv.DictReader(open(out.parent / "research-main/first_event.csv")):
        grp[int(r["width"])].append((bd[int(r["index"])], int(r["first_event_stage"]), int(r["index"])))
    names, prov, act = [], [], []
    mean = lambda v: sum(v) / len(v)
    L += ["", "## First empty column against difficulty (all deals of the study)", "", "| Won at beam width | Deals | Stock deals before the first event, mean | Proven minimum, mean | Opens before any stock deal | Opens at stage 4 or 5 |", "|---|---:|---:|---:|---:|---:|"]
    for w, v in sorted(grp.items()):
        names.append(f"{w:,}"); prov.append(mean([x[0] for x in v])); act.append(mean([x[1] for x in v]))
        L.append(f"| {w:,} | {len(v):,} | {act[-1]:.2f} | {prov[-1]:.2f} | {mean([x[1] == 0 for x in v]):.1%} | {mean([x[1] >= 4 for x in v]):.1%} |")
    later = [r for r in rows if r["class"].startswith("won later")]
    L.append(f"| won later | {len(later)} | {mean([r['earliest_stage_found'] for r in later]):.2f} (earliest found) | {mean([bd[r['index']] for r in later]):.2f} | {mean([r['earliest_stage_found'] == 0 for r in later]):.1%} | {mean([r['earliest_stage_found'] >= 4 for r in later]):.1%} |")
    fo = [r["earliest_stage_found"] for r in op if r["earliest_stage_found"] != ""]
    L.append(f"| open | {len(op)} | {mean(fo):.2f} (earliest found, {len(fo)} deals) | {mean([bd[r['index']] for r in op]):.2f} | {mean([x == 0 for x in fo]):.1%} | {mean([x >= 4 for x in fo]):.1%} |")
    L += ["", "The proven minimum here uses 3,000 abstract states for every deal, so that groups are comparable. The tables above use the stronger bounds."]
    # deck features
    rng = random.Random(1)
    F = {}
    for w, v in sorted(grp.items()):
        ids = [x[2] for x in v]
        ids = rng.sample(ids, 20000) if len(ids) > 20000 else ids
        F[f"won at {w:,}"] = [features(con.execute("SELECT deck FROM deals WHERE dataset='research' AND idx=?", (i,)).fetchone()[0]) for i in ids]
    F["won later"] = [features(r["deck"]) for r in later]
    F["open"] = [features(r["deck"]) for r in op]
    F["proven lost"] = [features(r["deck"]) for r in rows if r["class"].startswith("proven")]
    L += ["", "## Deck features (mean, no search involved)", "", "| Feature | " + " | ".join(f"{k} (n={len(v):,})" for k, v in F.items()) + " |", "|---|" + "---:|" * len(F)]
    for q in next(iter(F.values()))[0]:
        L.append(f"| {q} | " + " | ".join(f"{mean([x[q] for x in v]):.2f}" for v in F.values()) + " |")
    L += ["", "'Placeable cards': in the ten initial tops and each stock row, how many cards could sit on another card of the same row, counted by rank, summed over six rows. Groups above 20,000 deals are sampled."]
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    plt.rcParams.update({"font.size": 10, "text.color": INK, "axes.labelcolor": MUTED, "xtick.color": MUTED, "ytick.color": MUTED, "axes.edgecolor": GRID, "axes.facecolor": SURF, "figure.facecolor": SURF, "axes.spines.top": False,
                         "axes.spines.right": False, "axes.grid": True, "grid.color": GRID, "axes.axisbelow": True, "axes.titlelocation": "left", "axes.titlesize": 11})
    fig, ax = plt.subplots(1, 2, figsize=(11.5, 4.2), constrained_layout=True)
    x = range(len(names))
    for y, c, t in ((act, BLUE, "in the winning line"), (prov, ORANGE, "proven minimum")):
        ax[0].plot(x, y, color=c, lw=2, marker="o", ms=8, mec=SURF, mew=2)
        ax[0].annotate(t, (len(names) - 1, y[-1]), xytext=(9, 0), textcoords="offset points", va="center", color=INK)
        for i, v in enumerate(y):
            ax[0].annotate(f"{v:.1f}", (i, v), xytext=(0, 9 if c == BLUE else -16), textcoords="offset points", ha="center", color=INK)
    ax[0].set(title="Stock deals made before the first empty column (mean)", xlabel="Beam width needed to win", ylabel="Stock deals", xticks=list(x), xticklabels=names, ylim=(-.45, 5), xlim=(-.3, len(names) + .5))
    ax[0].grid(axis="x", visible=False)
    q = "placeable cards, all six rows"
    ys = [mean([f[q] for f in v]) for v in F.values()]
    se = [1.96 * (sum((f[q] - m) ** 2 for f in v) / max(1, len(v) - 1) / len(v)) ** .5 for v, m in zip(F.values(), ys)]
    k = range(len(ys))
    ax[1].errorbar(ys, k, xerr=se, fmt="o", color=BLUE, ms=8, mec=SURF, mew=2, elinewidth=2)
    for i, y in enumerate(ys):
        ax[1].annotate(f"{y:.1f}", (y, i), xytext=(0, 9), textcoords="offset points", ha="center", color=INK)
    ax[1].set(title="Placeable cards (mean, 95% interval)", xlabel="Cards in the tops and stock rows that fit on another", yticks=list(k), yticklabels=[f"{t} (n={len(v):,})" for t, v in F.items()])
    ax[1].invert_yaxis()
    ax[1].margins(y=.12)
    ax[1].grid(axis="y", visible=False)
    fig.savefig(out / "mechanism.png", dpi=170)
    fig.savefig(out / "mechanism.svg")
    L += ["", "![Stock deals before the first empty column, and placeable cards](mechanism.png)"]
    (out / "unresolved.md").write_text("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main(*sys.argv[1:])
