"""One source for the exploratory counts of the primary million: reads reports/open72/witnesses.csv and writes the numbers into README.md, STATUS.md, docs/open_questions.md and reports/open72/open_now.txt.
python tools/update_counts.py [--check]   LOST: deals of the 72 proven lost by two programs, listed in reports/open72/lost.txt (may be missing)."""
import csv
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]


def bound(w, n=1000000):
    """One-sided 95% Clopper-Pearson lower limit, by bisection on the exact binomial tail (losses are few)."""
    from math import exp, lgamma, log, log1p
    lo, hi = 0.0, 0.01
    for _ in range(200):
        q = (lo + hi) / 2
        t = sum(exp(lgamma(n + 1) - lgamma(k + 1) - lgamma(n - k + 1) + k * log(q) + (n - k) * log1p(-q)) for k in range(n - w + 1)) if q else 1
        lo, hi = (q, hi) if t > 0.05 else (lo, q)
    return 100 * (1 - lo)


rows = list(csv.DictReader(open(root / "reports/open72/witnesses.csv")))
deals = [l.split() for l in open(root / "reports/open72/open72.txt")]
W = {r["index"]: r for r in rows if r["milestone"] == "W"}
f = root / "reports/open72/lost.txt"
lost = {l.split()[0] for l in open(f)} if f.exists() else set()
assert not lost & set(W)
out = subprocess.run([sys.executable, root / "certify/wincheck.py", "-"], input="\n".join(r["deck"] + "\t" + r["line"] for r in W.values()), text=True, capture_output=True).stdout
assert out.startswith(f"{len(W)} lines win, 0 rejected"), out
left = [d for d in deals if d[0] not in W and d[0] not in lost]
nl, nw = 8 + len(lost), 1000000 - 8 - 72 + len(W)
b = f"{int(bound(nw) * 10000) / 10000:.4f}"
edits = [("README.md", r"999,\d{3} won, \d+ proven unwinnable, \d+ unknown; 95% lower bound 99\.\d+%", f"{nw:,} won, {nl} proven unwinnable, {len(left)} unknown; 95% lower bound {b}%"),
         ("STATUS.md", r"(\| `research` \| with exploratory work \| 1,000,000 \|) [\d,]+ \| \d+ \| \d+ \|", rf"\1 {nw:,} | {nl} | {len(left)} |"),
         ("docs/open_questions.md", r"Can the \d+ open deals", f"Can the {len(left)} open deals"), ("docs/open_questions.md", r"All \d+ won deals", f"All {len(W)} won deals")]
bad = 0
for p, a, r in edits:
    s = (root / p).read_text()
    t, n = re.subn(a, r, s)
    assert n == 1, (p, a, n)
    bad += s != t
    if "--check" not in sys.argv:
        (root / p).write_text(t)
if "--check" not in sys.argv:
    (root / "reports/open72/open_now.txt").write_text("".join(" ".join(d) + "\n" for d in left))
print(f"won {nw:,} lost {nl} open {len(left)} bound {b}%" + (f"; {bad} places out of date" if "--check" in sys.argv else ""))
sys.exit("--check" in sys.argv and bad > 0)
