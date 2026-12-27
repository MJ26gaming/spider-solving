"""Compare two runs of the frozen study and pool them. python -m spiderlab.replicate DB1 NAME1 LOSSES1 DB2 NAME2 LOSSES2 OUT.md

The tests below were written down before the replication finished: Fisher's exact test (two-sided) on the share won by the frozen run, on the win rate at each beam width among the
deals that reached it, and on structural losses; Holm's correction over these seven. Solution lengths are compared by the largest gap between distribution functions. LOSSES: lines "rule index deck"."""
import json
import sys

from scipy.stats import fisher_exact, ks_2samp

from . import db, stats


def load(path, name, losses):
    con = db.connect(path, True)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    assert e["state"] == "finished" and e["kind"] == "primary"
    per = [(r[0], r[1]) for r in con.execute("SELECT COUNT(*),SUM(status='SOLVED') FROM attempts WHERE experiment=? GROUP BY stage ORDER BY stage", (e["id"],))]
    gpu = [r[0] for r in con.execute("SELECT SUM(gpu) FROM attempts WHERE experiment=? GROUP BY stage ORDER BY stage", (e["id"],))]
    moves = [r[0] for r in con.execute("SELECT moves FROM attempts WHERE experiment=? AND status='SOLVED'", (e["id"],))]
    lost = [l.split()[1] for l in open(losses) if l.strip()]
    keep = ("dataset", "start", "count", "budgets", "solver_args", "build", "generator", "ruleset", "git_commit")
    return dict(n=e["count"], won=sum(s for _, s in per), lost=len(lost), per=per, gpu=gpu, moves=moves, conf={k: e[k] for k in keep}, widths=json.loads(e["budgets"]))


def bounds(n, k, l):
    return [f"{x:.5%}" for x in (stats.lower_bound(k, n), stats.lower_bound(k, n, .99), stats.upper_bound(n - l, n), stats.lower_bound(k, n, .975), stats.upper_bound(n - l, n, .975))]


def main(a):
    A, B = load(*a[:3]), load(*a[3:6])
    assert {k: v for k, v in A["conf"].items() if k not in ("dataset", "git_commit")} == {k: v for k, v in B["conf"].items() if k not in ("dataset", "git_commit")}
    n, k, l = A["n"] + B["n"], A["won"] + B["won"], A["lost"] + B["lost"]
    f2 = lambda x, N, y, M: fisher_exact([[x, N - x], [y, M - y]])[1]
    tests = [("won by the frozen run", A["won"], A["n"], B["won"], B["n"])]
    tests += [(f"won at width {w:,}, of those tried", p[1], p[0], q[1], q[0]) for w, p, q in zip(A["widths"], A["per"], B["per"])]
    tests.append(("structural losses", A["lost"], A["n"], B["lost"], B["n"]))
    ps = [f2(*t[1:]) for t in tests]
    holm, worst = {}, 0
    for r, i in enumerate(sorted(range(len(ps)), key=lambda i: ps[i])):
        worst = max(worst, min(1, ps[i] * (len(ps) - r)))
        holm[i] = worst
    ks = ks_2samp(A["moves"], B["moves"])
    row = lambda t, v: "| " + t + " | " + " | ".join(v) + " |"
    ba, bb, bp = bounds(A["n"], A["won"], A["lost"]), bounds(B["n"], B["won"], B["lost"]), bounds(n, k, l)
    L = ["# Primary study and replication", "", "Same program, binaries, widths and settings (enforced by hash); different deals, both fixed in advance.", "",
         "| | Primary | Replication | Pooled |", "|---|---:|---:|---:|",
         row("Deals", [f"{x:,}" for x in (A["n"], B["n"], n)]), row("Verified winning", [f"{x:,}" for x in (A["won"], B["won"], k)]),
         row("Proven unwinnable (rules declared at the freeze)", [f"{x:,}" for x in (A["lost"], B["lost"], l)]),
         row("Unknown", [f"{x:,}" for x in (A["n"] - A["won"] - A["lost"], B["n"] - B["won"] - B["lost"], n - k - l)])]
    for i, t in enumerate(("One-sided 95% lower bound", "One-sided 99% lower bound", "One-sided 95% upper bound", "Simultaneous 95% interval, lower", "Simultaneous 95% interval, upper")):
        L.append(row(t, [ba[i], bb[i], bp[i]]))
    L += ["", "Pooling is appropriate here: both samples are independent, of fixed size, from the same generator and judged by the same fixed method, so together they are one sample of two million. "
          "The replication alone is the cleaner evidence, since its deals were untouched by any development.", "", "## Do the two agree?", "",
          "| Quantity | Primary | Replication | Fisher p | Holm-adjusted p |", "|---|---:|---:|---:|---:|"]
    for i, t in enumerate(tests):
        L.append(f"| {t[0]} | {t[1]:,} of {t[2]:,} ({t[1] / t[2]:.4%}) | {t[3]:,} of {t[4]:,} ({t[3] / t[4]:.4%}) | {ps[i]:.3f} | {holm[i]:.3f} |")
    L += [f"| solution length, largest gap between distributions | | {ks.statistic:.5f} | {ks.pvalue:.3f} | not in the family |", "",
          "| Width | GPU s per extra win, primary | replication |", "|---:|---:|---:|"]
    L += [f"| {w:,} | {g / p[1]:.4g} | {h / q[1]:.4g} |" for w, p, q, g, h in zip(A["widths"], A["per"], B["per"], A["gpu"], B["gpu"])]
    L += ["", "GPU times are not a controlled comparison: other analysis work ran on the CPU beside both studies.", "", "A large p-value is not proof that the rates are equal; it says a difference of this size is ordinary for two samples of a million."]
    d = A["won"] / A["n"] - B["won"] / B["n"]
    pa, pb = A["won"] / A["n"], B["won"] / B["n"]
    se = (pa * (1 - pa) / A["n"] + pb * (1 - pb) / B["n"]) ** .5
    L.append(f"Difference in the share won: {d * 1e6:+.0f} per million, 95% interval {(d - 1.96 * se) * 1e6:+.0f} to {(d + 1.96 * se) * 1e6:+.0f} (normal approximation).")
    open(a[6], "w").write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main(sys.argv[1:])
