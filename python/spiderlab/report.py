"""Reproducible Markdown report for one experiment: tables, CSV files and (if matplotlib is present) plots."""
import csv
import json
import pathlib

from . import db, stats


def fmt(x, d=3):
    return "undetermined (censored)" if x is None else f"{x:.{d}f}"


def build(path, name, out):
    con = db.connect(path, True)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    out = pathlib.Path(out)
    out.mkdir(parents=True, exist_ok=True)
    rows = con.execute("SELECT idx,stage,budget,status,wall,cpu,expanded,generated,moves,peak_memory FROM attempts WHERE experiment=? ORDER BY idx,stage", (e["id"],)).fetchall()
    deals = {}
    for r in rows:
        d = deals.setdefault(r["idx"], {"wall": 0, "cpu": 0, "exp": 0, "status": "UNKNOWN", "moves": None})
        d["wall"] += r["wall"] or 0
        d["cpu"] += r["cpu"] or 0
        d["exp"] += r["expanded"] or 0
        if r["status"] in ("SOLVED", "PROVEN_UNSOLVABLE"):
            d.update(status=r["status"], moves=r["moves"])
    n = len(deals)
    solved = [d for d in deals.values() if d["status"] == "SOLVED"]
    k, p = len(solved), sum(d["status"] == "PROVEN_UNSOLVABLE" for d in deals.values())
    u, cpu, exp = n - k - p, sum(d["cpu"] for d in deals.values()), sum(d["exp"] for d in deals.values())
    walls, nodes = [d["wall"] for d in solved], [d["exp"] for d in solved]
    budgets = json.loads(e["budgets"])
    gpu = e["solver_args"].startswith("gpubeam")
    unit = "Beam width" if gpu else "Budget (s)"
    L = [f"# Experiment `{name}`", "",
         f"Dataset `{e['dataset']}`, {n} of {e['count']} deals attempted, state `{e['state']}`. Ruleset `{e['ruleset']}`, generator `{e['generator']}`.",
         f"Solver `{e['solver_args']}` at commit `{e['git_commit']}`, build `{e['build']}`.", ""]
    if n < e["count"]:
        L += ["**Incomplete experiment: proportions below cover only the deals attempted.**", ""]
    L += ["| Outcome | Deals | Proportion |", "|---|---:|---:|", f"| Verified solved | {k} | {k / n:.4%} |",
          f"| Proven unwinnable | {p} | {p / n:.4%} |", f"| Unknown | {u} | {u / n:.4%} |", "",
          f"- Winnability, exact one-sided 95% lower bound (unknowns counted as losses): **{stats.lower_bound(k, n):.4%}**",
          f"- Winnability, exact one-sided 95% upper bound (from proven losses only): **{stats.upper_bound(n - p, n):.4%}**",
          "- Unknown deals are unresolved, not unwinnable.", "", "## Solve rate by budget", "",
          f"| {unit} | Attempted | Solved at this stage | Cumulative solved | Rate |", "|---:|---:|---:|---:|---:|"]
    curve, c = [], 0
    for i, b in enumerate(budgets):
        a = [r for r in rows if r["stage"] == i]
        s = sum(r["status"] == "SOLVED" for r in a)
        c += s
        curve.append((b, len(a), s, c, c / n))
        L.append(f"| {b} | {len(a)} | {s} | {c} | {c / n:.4%} |")
    L += ["", "## Cost", "", "| Measure | Value |", "|---|---:|"]
    for q in () if gpu else (.5, .9, .95, .99, .999):  # GPU deals are solved in batches; per-deal time is not meaningful
        L.append(f"| Solve time P{100 * q:g} (s, all stages, unknowns censored) | {fmt(stats.quantile(walls, q, u))} |")
    if gpu and k:
        g = con.execute("SELECT SUM(gpu) FROM attempts WHERE experiment=?", (e["id"],)).fetchone()[0]
        L += [f"| GPU wall time (h) | {g / 3600:.3f} |", f"| Solutions per GPU hour | {k / g * 3600:,.0f} |",
              f"| Median solution length (moves) | {stats.quantile([d['moves'] for d in solved], .5)} |"]
    elif k:
        L += [f"| Nodes expanded per CPU second | {exp / cpu:,.0f} |", f"| Median nodes per solution | {stats.quantile(nodes, .5):,} |",
              f"| Median solution length (moves) | {stats.quantile([d['moves'] for d in solved], .5)} |",
              f"| Largest search memory (MiB) | {max((r['peak_memory'] or 0) for r in rows) / 2**20:.0f} |",
              f"| Total solver CPU (h) | {cpu / 3600:.3f} |", f"| Solutions per CPU hour | {k / cpu * 3600:,.0f} |",
              "| Solutions per kWh | not measured (RAPL counters need root) |"]
    bad = [i for i, d in deals.items() if d["status"] == "UNKNOWN"]
    L += ["", "## Unresolved deals", "", ", ".join(map(str, bad[:400])) or "none"]
    with open(out / "deals.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["idx", "status", "wall_s", "cpu_s", "expanded", "moves"])
        w.writerows((i, d["status"], f"{d['wall']:.6f}", f"{d['cpu']:.6f}", d["exp"], d["moves"]) for i, d in sorted(deals.items()))
    with open(out / "curve.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["budget_s", "attempted", "solved", "cumulative", "rate"])
        w.writerows(curve)
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        plt.rcParams.update({"axes.spines.top": False, "axes.spines.right": False, "axes.grid": True, "grid.alpha": .25})
        fig, ax = plt.subplots(1, 2, figsize=(11, 4), constrained_layout=True)
        w = sorted(walls)
        ax[0].semilogx(w, [100 * (i + 1) / n for i in range(len(w))], color="#1f7a5c", lw=2)
        ax[0].set(xlabel="Cumulative solver time per deal (s)", ylabel="Deals solved (%)", title="Solve rate against time")
        ax[1].hist([d["moves"] for d in solved], bins=40, color="#1f7a5c")
        ax[1].set(xlabel="Solution length (moves including deals)", ylabel="Deals", title="Solution length (not minimised)")
        fig.savefig(out / "curves.png", dpi=150)
        L += ["", "![Solve rate and solution length](curves.png)"]
    except ImportError:
        L += ["", "(Plots skipped: matplotlib not installed.)"]
    (out / "report.md").write_text("\n".join(L) + "\n")
    print(out / "report.md")
