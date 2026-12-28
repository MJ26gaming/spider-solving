"""Totals of both million-deal samples, from the evidence the two update scripts checked. Only SPIDER_PUBLISH_DOCS=1 writes reports/combined.md. python tools/update_combined.py [--check]"""
import os
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "tools"))
src = (root / "tools/update_counts.py").read_text()
ns = {}
exec(src[src.index("def bound"):src.index("rows = ")], ns)  # the one-sided bound, one definition only
bound, N = ns["bound"], 1000000


publish = os.environ.get("SPIDER_PUBLISH_DOCS") == "1"
check = "--check" in sys.argv


def counts(script):
    out = subprocess.run([sys.executable, root / "tools" / script, "--check"] + ([] if publish or check else ["--evidence-only"]), capture_output=True, text=True, check=True).stdout
    return [int(x.replace(",", "")) for x in re.search(r"won ([\d,]+) lost (\d+) open (\d+)", out).groups()]


show = lambda b: f"{int(b * 100000) / 100000:.5f}%"  # rounded down
P, Q = counts("update_counts.py"), counts("update_replication.py")
C = [a + b for a, b in zip(P, Q)]
F = ((999831, 3, 166), (999844, 3, 153))
assert sum(P) == sum(Q) == N
need = next(w for w in range(2 * N - 200, 2 * N) if bound(w, 2 * N) >= 99.995)
L = ["# Counts of both million-deal samples", "", "Written by `tools/update_combined.py` from replayed winning lines and listed proofs. Do not edit.", "",
     "| Sample | Kind | Won | Proven lost | Unknown | One-sided 95% lower bound, winnable |", "|---|---|---:|---:|---:|---:|"]
for name, kind, (w, l, u), n in (("Primary", "**frozen**", F[0], N), ("Replication", "**frozen**", F[1], N), ("Primary", "exploratory", P, N), ("Replication", "exploratory", Q, N), ("Both", "exploratory", C, 2 * N)):
    L.append(f"| {name} | {kind} | {w:,} | {l} | {u} | {show(bound(w, n))} |")
L += ["", "Frozen: program, settings and analysis were fixed before the first deal; only these rows measure the solver. Exploratory: the same deals, classified further with any method that worked, chosen after the frozen results were known.",
      "A win is a move list that is replayed; a loss is a proof. Which method found it does not matter for the bound, because the deals were fixed beforehand and every unknown deal counts as not won.",
      f"For reference: a bound of 99.995% for both samples together takes {need:,} wins; there are {C[0]:,}.", ""]
t, p = "\n".join(L), root / "reports/combined.md"
old = p.read_text() if p.exists() else ""
if publish and not check:
    p.write_text(t)
print(f"combined: won {C[0]:,} lost {C[1]} open {C[2]} bound {show(bound(C[0], 2 * N))}, reference {need:,}" + ("; out of date" if "--check" in sys.argv and old != t else ""))
if check:
    # Check the public narrative without rewriting it during an evidence run.
    status = (root / "STATUS.md").read_text()
    readme = (root / "README.md").read_text()
    summary = (root / "docs/summary.md").read_text()
    questions = (root / "docs/open_questions.md").read_text()
    def require(page, expected, name):
        if expected not in page:
            sys.exit(f"{name} needs coordinator review. Expected {expected!r}")
    for cohort, row in (("research", P), ("replication", Q)):
        line = next((s for s in status.splitlines() if s.startswith(f"| `{cohort}` | with exploratory work")), "")
        require(line, f"| {row[0]:,} | {row[1]} | {row[2]} |", "STATUS.md")
    require(summary, f"{C[0]:,} won, {C[1]} lost, {C[2]} undecided", "docs/summary.md")
    require(questions, f"Can the {P[2]} open deals", "docs/open_questions.md")
    for name, row in (("primary", P), ("replication", Q)):
        line = next((s for s in readme.splitlines() if s.startswith(f"| [Exploratory {name}]")), "")
        require(line, f"| {row[0]:,} | {row[1]} | {row[2]} | {show(bound(row[0], N))} |", "README.md")
    require(readme, f"{C[0]:,} of 2,000,000 deals", "README.md")
    require(readme, f"win for {C[1]} more", "README.md")
    require(readme, f"{C[2]} deals remain open", "README.md")
    require(readme, f"bound is {show(bound(C[0], 2*N))}", "README.md")
    require(readme, f"{C[0]/(2*N):.4%}", "README.md")
    require(readme, f"accepts {Q[0]-F[1][0]} lines", "README.md")
sys.exit(check and old != t)
