"""Figures of the research artifact. python research/figures.py PRIMARY_DB REPLICATION_DB (needs matplotlib; run from the repository root)"""
import glob
import pathlib
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

sys.path.insert(0, "python")
from spiderlab import db, stats  # noqa: E402

OUT = pathlib.Path("research/figures")
INK, SOFT, GRID, A, B = "#191919", "#666666", "#e4e4e4", "#257de0", "#f47230"
plt.rcParams.update({"font.family": "sans-serif", "font.size": 10, "text.color": INK, "axes.labelcolor": SOFT, "xtick.color": SOFT, "ytick.color": SOFT, "axes.edgecolor": GRID, "svg.hashsalt": "spider",
                     "axes.spines.top": False, "axes.spines.right": False, "axes.titlelocation": "left", "axes.titlesize": 12, "axes.titlecolor": INK})


def save(f, name):
    f.savefig(OUT / f"{name}.svg", bbox_inches="tight", metadata={"Date": None})
    f.savefig(OUT / f"{name}.png", dpi=200, bbox_inches="tight")
    plt.close(f)


def study(path, name):
    con = db.connect(path, True)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    return e["count"], con.execute("SELECT width,COUNT(*),SUM(status='SOLVED') FROM attempts WHERE experiment=? GROUP BY stage ORDER BY stage", (e["id"],)).fetchall()


def widths(p, r):
    f, x = plt.subplots(figsize=(6.4, 3.9))
    for (n, rows), c, m, name, dy in ((p, A, "o", "Primary", 9), (r, B, "s", "Replication", -15)):
        left = [(t - s) / n * 1e6 for _, t, s in rows]
        x.plot([w for w, _, _ in rows], left, color=c, lw=2, marker=m, ms=8, mec="white", mew=1.5, label=name)
        x.annotate(f"{left[-1]:.0f}", (rows[-1][0], left[-1]), textcoords="offset points", xytext=(10, dy / 2), color=INK)
    x.set(xscale="log", yscale="log", xlabel="Beam width", ylabel="Deals still unsolved, per million")
    x.set_title("Every tenfold widening leaves about a tenth unsolved, in both samples")
    x.grid(axis="y", color=GRID, lw=.8)
    x.set_axisbelow(True)
    x.legend(frameon=False)
    save(f, "unsolved_by_width")


def intervals(rows):
    f, x = plt.subplots(figsize=(6.4, 2.6))
    for i, (name, n, k, lost) in enumerate(rows):
        lo, hi = stats.lower_bound(k, n, .975), stats.upper_bound(n - lost, n, .975)
        x.plot([100 * lo, 100 * hi], [-i, -i], color=A, lw=4, solid_capstyle="round")
        x.annotate(f"{100 * lo:.4f}% to {100 * hi:.4f}%", (100 * lo, -i), textcoords="offset points", xytext=(0, 9), color=INK, fontsize=9)
    x.set_yticks([-i for i in range(len(rows))], [r[0] for r in rows])
    x.set(ylim=(-len(rows) + .4, .7), xlim=(99.975, 100.0005), xlabel="Share of random deals that can be won, %")
    x.set_title("Simultaneous 95% intervals")
    x.ticklabel_format(useOffset=False)
    x.grid(axis="x", color=GRID, lw=.8)
    x.set_axisbelow(True)
    x.tick_params(axis="y", length=0)
    save(f, "intervals")


def stages():
    h = [0] * 7
    for g in glob.glob("reports/natural/late/*.log"):
        w = open(g).read().split("\n")[-2].split()
        for i in range(6):
            h[i] += int(w[5 + i])
        h[6] += int(w[-1])
    assert sum(h) == 10**9, h
    f, x = plt.subplots(figsize=(6.4, 3.7))
    b = x.bar(range(7), h, color=[A] * 6 + [B], width=.72)
    for r, v in zip(b, h):
        x.annotate(f"{v:,}", (r.get_x() + r.get_width() / 2, v), textcoords="offset points", xytext=(0, 4), ha="center", color=INK, fontsize=9)
    x.set(yscale="log", ylim=(1e3, 4e9), ylabel="Deals out of one billion", xlabel="Stock rows needed before the first possible empty column or run (at least)")
    x.set_xticks(range(7), ["0", "1", "2", "3", "4", "5", "never:\nproven lost"])
    x.set_title("Each further stock row makes such deals about eight times rarer")
    x.grid(axis="y", color=GRID, lw=.8)
    x.set_axisbelow(True)
    save(f, "first_possible_event")


def main(a):
    OUT.mkdir(parents=True, exist_ok=True)
    stages()
    if len(a) < 2:
        return
    p, r = study(a[0], "research-main"), study(a[1], "replication-main")
    widths(p, r)
    lost = [int(x) for x in a[2:4]]
    k = [sum(s for _, _, s in q[1]) for q in (p, r)]
    intervals([("Primary", p[0], k[0], lost[0]), ("Replication", r[0], k[1], lost[1]), ("Pooled", p[0] + r[0], sum(k), sum(lost))])


if __name__ == "__main__":
    main(sys.argv[1:])
