"""Where on winning lines of the primary study does the constructive finisher take over? Writes reports/conjectures/finisher.csv."""
import random
import sqlite3
import statistics
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

DB, OUT, N = sys.argv[1], sys.argv[2], int(sys.argv[3])
c = sqlite3.connect(f"file:{DB}?mode=ro&immutable=1", uri=True)
g = random.Random(2)
e = c.execute("select id from experiments where name='research-main'").fetchone()[0]
won = {}
for i, st in c.execute("select idx,stage from attempts where experiment=? and status='SOLVED'", (e,)):
    won.setdefault(st, []).append(i)
jobs = []
for st in sorted(won):
    rows = []
    for i in sorted(g.sample(won[st], min(N, len(won[st])))):
        d, s = c.execute("select deck,solution from attempts a join deals d using(dataset,idx) where a.dataset='research' and a.idx=? and experiment=? and stage=?", (i, e, st)).fetchone()
        rows.append(f"{i} {d}\t{s}\n")
    jobs.append((st, "".join(rows), len(rows)))
with ThreadPoolExecutor(5) as ex:
    res = list(ex.map(lambda j: subprocess.run(["build/finish_test", "lines"], input=j[1], text=True, capture_output=True, check=True).stdout.splitlines(), jobs))
with open(OUT, "w") as f:
    f.write("beam_step,index,moves_until,line_length,cards_left,runs_done,face_down_left,moves_after_last_row\n")
    for (st, _, n), out in zip(jobs, res):
        r = [list(map(int, l.split())) for l in out if "never" not in l]
        f.writelines(f"{st}," + ",".join(map(str, x)) + "\n" for x in r)
        assert len(out) == n
        m = lambda k: statistics.mean(x[k] for x in r)
        print(f"step {st}: lines {n}, taken over {len(r)}, cards left {m(3):.1f}, runs done {m(4):.2f}, face down {m(5):.1f}, moves after last row {m(6):.1f}, already right after the last row {sum(x[6] == 0 for x in r) / len(r):.1%}, with no run done yet {sum(x[4] == 0 for x in r) / len(r):.1%}")
