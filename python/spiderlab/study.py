"""Final tables and figures of a primary study: python -m spiderlab.study DB EXPERIMENT HW.csv OUT [LOSSES.txt]

LOSSES.txt: lines "rule index deck" for unresolved deals condemned by the declared rules. Only reads the database."""
import collections
import csv
import json
import pathlib
import sys

from . import db, stats

INK, MUTED, GRID, BLUE, SURF = "#191919", "#666666", "#e6e6e6", "#257de0", "#ffffff"


def main(path, name, hw, out, losses=None):
    con = db.connect(path, True)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    eid, widths, N = e["id"], json.loads(e["budgets"]), e["count"]
    out = pathlib.Path(out)
    out.mkdir(parents=True, exist_ok=True)
    per = con.execute("SELECT stage,COUNT(*) a,SUM(status='SOLVED') s,SUM(gpu) g,SUM(status='ERROR') err,SUM(note LIKE '%overflow%') ov,"
                      "SUM(note LIKE '%clamped%') cl,SUM(note LIKE '%full%') fu,SUM(note LIKE '%crowded%') cr FROM attempts WHERE experiment=? GROUP BY stage ORDER BY stage", (eid,)).fetchall()
    n = con.execute("SELECT COUNT(DISTINCT idx) FROM attempts WHERE experiment=?", (eid,)).fetchone()[0]
    unresolved = [r[0] for r in con.execute("SELECT idx FROM attempts WHERE experiment=? GROUP BY idx HAVING SUM(status='SOLVED')=0 ORDER BY idx", (eid,))]
    lost = {int(l.split()[1]): l.split()[0] for l in open(losses)} if losses else {}
    assert set(lost) <= set(unresolved)
    k, p = n - len(unresolved), len(lost)
    u = n - k - p
    L = [f"# Frozen study `{name}`", "", f"{n:,} of {N:,} deals of dataset `{e['dataset']}`, commit `{e['git_commit']}`, state `{e['state']}`.", ""]
    if n < N or e["state"] != "finished":
        L += ["**INCOMPLETE: interim numbers.**", ""]
    L += ["| Outcome | Deals | Share |", "|---|---:|---:|", f"| Verified winning | {k:,} | {k / n:.4%} |", f"| Proven unwinnable | {p:,} | {p / n:.4%} |", f"| Unknown | {u:,} | {u / n:.4%} |", "",
          "| Bound on winnability (exact Clopper-Pearson) | Value |", "|---|---:|",
          f"| One-sided 95% lower (unknowns counted as losses) | {stats.lower_bound(k, n):.5%} |", f"| One-sided 99% lower | {stats.lower_bound(k, n, .99):.5%} |",
          f"| One-sided 95% upper (proven losses only) | {stats.upper_bound(n - p, n):.5%} |",
          f"| Simultaneous 95% interval (97.5% each side) | {stats.lower_bound(k, n, .975):.5%} to {stats.upper_bound(n - p, n, .975):.5%} |", "",
          "## Beam widths", "", "| Width | Attempted | Won | Win rate of those left | Cumulative | GPU hours | GPU s per extra win | Batches' notes (deals) |", "|---:|---:|---:|---:|---:|---:|---:|---|"]
    c, curve = 0, []
    for r in per:
        c += r["s"]
        note = ", ".join(f"{t} {r[q]:,}" for t, q in (("overflow", "ov"), ("clamped", "cl"), ("log full", "fu"), ("crowded table", "cr"), ("ERROR", "err")) if r[q])
        curve.append((widths[r["stage"]], r["a"], r["s"], c, c / n, r["g"] / 3600, r["g"] / max(1, r["s"])))
        L.append(f"| {widths[r['stage']]:,} | {r['a']:,} | {r['s']:,} | {r['s'] / r['a']:.2%} | {c / n:.4%} | {r['g'] / 3600:.3f} | {r['g'] / max(1, r['s']):.4g} | {note or 'none'} |")
    with open(out / "widths.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["width", "attempted", "won", "cumulative", "rate", "gpu_hours", "gpu_s_per_win"])
        w.writerows(curve)
    ss = con.execute("SELECT started,ended,wall FROM sessions WHERE experiment=?", (eid,)).fetchall()
    wall = sum(s["wall"] or 0 for s in ss)
    rows = [r for r in csv.DictReader(open(hw))]
    import calendar
    import time
    span = [(calendar.timegm(time.strptime(s["started"], "%Y-%m-%dT%H:%M:%SZ")), calendar.timegm(time.strptime(s["ended"], "%Y-%m-%dT%H:%M:%SZ"))) for s in ss if s["ended"]]
    rows = [r for r in rows if any(a <= float(r["unix"]) <= b for a, b in span)]
    col = lambda q: [float(r[q]) for r in rows if r.get(q) not in ("", "None", None)]
    mean = lambda v: sum(v) / len(v)
    L += ["", "## Resources", "", "| Measure | Value |", "|---|---:|", f"| Wall time | {wall / 3600:.2f} h in {len(ss)} session(s) |", f"| Deals per second, overall | {n / wall:.0f} |"]
    if rows:
        t = [float(r["unix"]) for r in rows]
        wt = col("gpu_watts")
        kwh = sum((b - a) * (x + y) / 2 for a, b, x, y in zip(t, t[1:], wt, wt[1:]) if b - a < 60) / 3.6e6
        L.append(f"| GPU busy, mean | {mean(col('gpu_percent')):.0f}% |")
        if col("cpu_percent"):
            L += [f"| CPU busy, mean (whole machine, includes my parallel analysis work) | {mean(col('cpu_percent')):.0f}% |", f"| Solver host memory, peak | {max(col('solver_rss_gib')):.2f} GiB |",
                  f"| System memory in use, peak | {max(col('mem_used_gib')):.1f} GiB |", f"| Database growth | {(max(col('db_bytes')) - min(col('db_bytes'))) / 2**30:.2f} GiB |"]
        if col("anon_gib"):
            L += [f"| Memory allocated by all project processes together, peak (kernel accounting, includes analysis work beside the run) | {max(col('anon_gib')):.1f} GiB |",
                  f"| The same with file cache, peak; hard limit 24 GiB | {max(col('current_gib')):.1f} GiB |", f"| Processes stopped by the limit | {int(max(col('oom_kills')) - min(col('oom_kills')))} |"]
        L += [f"| VRAM in use, peak (whole GPU) | {max(col('vram_used_gib') or col('vram_gib')):.1f} GiB |",
              f"| GPU board energy (power sensor samples) | {kwh:.2f} kWh, mean {mean(wt):.0f} W |", "| CPU and system energy | not measured |", f"| Verified wins per GPU kWh | {k / kwh:,.0f} |"]
    ln = [r[0] for r in con.execute("SELECT moves FROM attempts WHERE experiment=? AND status='SOLVED'", (eid,))]
    ln.sort()
    q = lambda x: ln[min(len(ln) - 1, int(x * len(ln)))]
    L += ["", f"Solution length, not minimised: median {q(.5)}, 1% to 99% {q(.01)} to {q(.99)}, range {ln[0]} to {ln[-1]} moves."]
    with open(out / "unresolved.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["index", "class", "deck"])
        for i in unresolved:
            w.writerow([i, f"PROVEN_UNWINNABLE ({lost[i]})" if i in lost else "UNKNOWN", con.execute("SELECT deck FROM deals WHERE dataset=? AND idx=?", (e["dataset"], i)).fetchone()[0]])
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    plt.rcParams.update({"font.family": "sans-serif", "font.size": 10, "text.color": INK, "axes.labelcolor": MUTED, "xtick.color": MUTED, "ytick.color": MUTED, "axes.edgecolor": GRID, "axes.facecolor": SURF,
                         "figure.facecolor": SURF, "axes.spines.top": False, "axes.spines.right": False, "axes.grid": True, "grid.color": GRID, "axes.axisbelow": True, "axes.titlelocation": "left", "axes.titlesize": 11})
    fig, ax = plt.subplots(1, 3, figsize=(13.5, 4), constrained_layout=True)
    W = [r[0] for r in curve]
    left = [n - r[3] for r in curve]
    ax[0].loglog(W, left, color=BLUE, lw=2, marker="o", ms=8, mec=SURF, mew=2)
    for x, y in zip(W, left):
        ax[0].annotate(f"{y:,}", (x, y), xytext=(6, 6), textcoords="offset points", color=INK)
    ax[0].set(title=f"Deals still unresolved (of {n:,})", xlabel="Beam width", ylabel="Deals")
    ax[0].margins(x=.12, y=.12)
    ax[1].loglog(W, [r[6] for r in curve], color=BLUE, lw=2, marker="o", ms=8, mec=SURF, mew=2)
    for x, y in zip(W, [r[6] for r in curve]):
        ax[1].annotate(f"{y:.3g} s", (x, y), xytext=(-6, 8), textcoords="offset points", ha="right", color=INK)
    ax[1].set(title="Marginal cost of one more verified win", xlabel="Beam width", ylabel="GPU seconds")
    ax[1].margins(x=.2, y=.12)
    h = collections.Counter(x // 5 * 5 for x in ln)
    ax[2].bar(list(h), list(h.values()), width=4.2, align="edge", color=BLUE)
    ax[2].set(title="Solution length (not minimised)", xlabel="Moves, including stock deals", ylabel="Deals", xlim=(ln[0] - 5, q(.9995) + 10))
    ax[2].grid(axis="x", visible=False)
    for a in ax:
        a.minorticks_off()
    fig.savefig(out / "figures.png", dpi=170)
    fig.savefig(out / "figures.svg")
    L += ["", "![Unresolved deals, marginal cost, solution length](figures.png)", "", f"All {len(unresolved)} unresolved deals with decks and classification: `unresolved.csv`."]
    (out / "report.md").write_text("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main(*sys.argv[1:])
