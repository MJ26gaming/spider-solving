"""Starting lines for gpubeam: every position along the stored milestone lines of the open deals, from stock row MINROWS on, minus those already used.
python tools/milestone_starts.py MINROWS OUT USED... < nothing"""
import glob
import pathlib
import random
import re
import sys

root = pathlib.Path(__file__).resolve().parents[1] / "reports/open72"
rows, out, used = int(sys.argv[1]), sys.argv[2], sys.argv[3:]
deck = dict(l.split() for l in open(root / "open_now.txt"))
old = {(l.split("#")[0], l.split()[2]) for f in used for l in open(f)}
new = {}
for f in glob.glob(str(root / "milestones/*.txt")) + glob.glob(str(root / "runs/*.txt")) + glob.glob(str(root / "recovery/archive*.txt")):
    for l in open(f):
        x = l.split()
        if len(x) > 2 and re.fullmatch(r"[ER]\d|XS?", x[1]) and x[0].split("#")[0] in deck:
            i, m = x[0].split("#")[0], x[2:]
            for k in range(1, len(m) + 1):
                if m[:k].count("D") >= rows and (i, ",".join(m[:k])) not in old:
                    new[i, ",".join(m[:k])] = 1
L = [f"{i}#s{n} {deck[i]} {m}\n" for n, (i, m) in enumerate(new)]
random.Random(1).shuffle(L)
open(out, "w").writelines(L)
print(len(L), "new starts,", len({l.split("#")[0] for l in L}), "deals")
