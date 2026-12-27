"""Totals of both million-deal samples, from the evidence the two update scripts checked. Writes reports/combined.md. python tools/update_combined.py [--check]"""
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


def counts(script):
    out = subprocess.run([sys.executable, root / "tools" / script, "--check"], capture_output=True, text=True, check=True).stdout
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
if "--check" not in sys.argv:
    p.write_text(t)
print(f"combined: won {C[0]:,} lost {C[1]} open {C[2]} bound {show(bound(C[0], 2 * N))}, reference {need:,}" + ("; out of date" if "--check" in sys.argv and old != t else ""))
sys.exit("--check" in sys.argv and old != t)
