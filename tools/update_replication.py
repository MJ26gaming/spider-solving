"""Exploratory results on the 153 deals the frozen replication left open: replays every stored winning line, lists wins, losses and open deals, refreshes the README table only in coordinator publication mode.
python tools/update_replication.py [--check]     --check writes nothing and fails if a file is out of date."""
import os
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "python"))
from spiderlab.milestones import replay  # noqa: E402

FROZEN = (999844, 3)  # won, lost in reports/replication-main/report.md
here, check, stale = root / "reports/replication-open", "--check" in sys.argv, []


def write(path, text):
    if not path.exists() or path.read_text() != text:
        stale.append(path.name)
        if not check:
            path.write_text(text)


deck = dict(l.split() for l in open(here / "open153.txt"))
win, seen = {}, {}
for f in sorted((here / "runs").glob("*.txt")):
    for l in open(f):
        w = l.split()
        if len(w) < 3 or not (w[0] == "LINE" or re.fullmatch(r"[ER]\d|XS?|W", w[1])):
            continue
        i = (w[1] if w[0] == "LINE" else w[0]).split("#")[0]
        for k, n in replay(deck[i], w[2:]).items():
            seen.setdefault(i, set()).add(k)
            if k == "W" and (i not in win or len(win[i]) > n):
                win[i] = w[2:2 + n]
claim = dict(l.split(":")[0].split()[:2] for l in open(here / "lost.txt")) if (here / "lost.txt").exists() else {}
lost = list(claim)
for i, c in claim.items():  # LOST-NO-EVENT: no column can be emptied, no run completed. LOST: it only cannot be won
    assert c in ("LOST", "LOST-NO-EVENT") and i in deck
    assert not seen.get(i, set()) & ({"W"} if c == "LOST" else {"E1", "R1", "W"}), f"{i}: a line contradicts the proof"
key = lambda i: int(i)
left = [i for i in sorted(deck, key=key) if i not in win and i not in lost]
write(here / "wins.txt", "".join(f"{deck[i]}\t{' '.join(win[i])}\n" for i in sorted(win, key=key)))
write(here / "open_now.txt", "".join(f"{i} {deck[i]}\n" for i in left))
count = lambda m: sum(m in s for s in seen.values())
table = f"""| | Won | Proven lost | Unknown |
|---|---:|---:|---:|
| Frozen replication | {FROZEN[0]:,} | {FROZEN[1]} | {len(deck)} |
| With this exploratory work | {FROZEN[0] + len(win):,} | {FROZEN[1] + len(lost)} | {len(left)} |

Won ({len(win)}): {", ".join(sorted(win, key=key))}.
Proven lost ({len(lost)}): {", ".join(sorted(lost, key=key)) or "none"}.
Deals of the 153 with a stored line to a first empty column: {count("E1")}; to a completed run: {count("R1")}. Every win passes both."""
p = here / "README.md"
s = p.read_text()
if (check and "--evidence-only" not in sys.argv) or os.environ.get("SPIDER_PUBLISH_DOCS") == "1":
    write(p, re.sub(r"<!-- table -->\n.*?<!-- end -->", lambda m: f"<!-- table -->\n{table}\n<!-- end -->", s, flags=re.S))
print(f"replication, exploratory: won {FROZEN[0] + len(win):,} lost {FROZEN[1] + len(lost)} open {len(left)}; {len(stale)} files out of date")
sys.exit(1 if check and stale else 0)
