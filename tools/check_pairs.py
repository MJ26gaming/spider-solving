"""Second proof of decisive mistakes: for LOST rows of tools/mistakes, certify/winless DECK -a "moves up to the position + the move".
python tools/check_pairs.py WINLESS WINS(id deck moves) ROWS.tsv OUT PROCS [PART/PARTS]   The win itself is replayed by tools/mistakes and tests."""
import concurrent.futures
import subprocess
import sys

exe, wins, rows, out, procs = sys.argv[1:6]
part, parts = map(int, sys.argv[6].split("/")) if len(sys.argv) > 6 else (0, 1)
deck = {l.split()[0]: l.split()[1] for l in open(wins)}
jobs = []
for l in open(rows):
    x = l.rstrip("\n").split("\t")
    if len(x) > 20 and x[3] == "LOST":
        jobs.append((x[0], x[1], x[2], x[4], (x[-1] + " " + x[2]).strip()))
jobs = jobs[part::parts]


def run(j):
    try:
        r = subprocess.run([exe, deck[j[0]], "-a", j[4], "-f", "4", "-b", "20000", "-m", "1"], capture_output=True, text=True, timeout=60).stdout.strip()
    except subprocess.TimeoutExpired:
        r = "no answer in 60 s"
    return j, r


ok = 0
with concurrent.futures.ThreadPoolExecutor(int(procs)) as p, open(out, "w") as f:
    for j, r in p.map(run, jobs):
        good = r.startswith("ACCEPTED")
        ok += good
        f.write(f"{j[0]}\t{j[1]}\t{j[2]}\t{j[3]}\t{'ACCEPTED' if good else r[:80]}\n")
print(len(jobs), "lost positions checked,", ok, "confirmed")
