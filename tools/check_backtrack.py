"""Second proof of every position tools/backtrack calls lost: certify/winless DECK -a MOVES, from the deck and the moves only.
python tools/check_backtrack.py WINLESS LINES OUT(of backtrack) RESULT PROCS"""
import concurrent.futures
import re
import subprocess
import sys

exe, lines, out, result, procs = sys.argv[1:6]
L = {}
for l in open(lines):
    w = l.split()
    L.setdefault(w[0], []).append(w)
at, jobs = {}, {}
for l in open(out):
    m = re.match(r"(\d+) (\S+) positions (\d+) rule-lost-from (\S+) .*lost-from (\S+) rows", l)
    if not m:
        continue
    k = at[m[1]] = at.get(m[1], -1) + 1
    w = L[m[1]][k]
    assert w[1] == m[2] and len(w) - 3 == int(m[3]) - 1, l[:80]
    if m[5] != "-":
        jobs[m[1], w[2], " ".join(w[3:3 + int(m[5])])] = m[5]


def run(j):
    try:
        r = subprocess.run([exe, j[1], "-a", j[2], "-f", "4", "-b", "20000", "-m", "1"], capture_output=True, text=True, timeout=60).stdout.strip()
    except subprocess.TimeoutExpired:
        r = "no answer in 60 s"
    return j, r


with concurrent.futures.ThreadPoolExecutor(int(procs)) as p:
    R = list(p.map(run, jobs))
with open(result, "w") as f:
    for j, r in sorted(R, key=lambda x: (int(x[0][0]), len(x[0][2]))):
        f.write(f"{j[0]} position after move {jobs[j]} [{j[2]}]: {r}\n")
print(len(R), "positions;", sum(r.startswith("ACCEPTED") for _, r in R), "confirmed lost;", sum("no answer" in r for _, r in R), "without answer;", sum("REJECTED" in r or not r for _, r in R), "rejected")
