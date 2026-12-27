"""Exploratory archive search on unresolved deals, stored as its own experiment.

python -m spiderlab.archive NAME DATASET SECONDS (all | i,j,...) [parallel=4] [threads=2] [width=200] [K=2]
'all' takes every deal of DATASET that has no win and no proof yet. Resumable: finished deals are skipped."""
import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed

from . import db, runner
from .verify import generate, verify


def main(path, name, dataset, seconds, which, parallel=4, threads=2, width=200, K=2):
    con = db.connect(path)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    if e is None:
        idx = [r[0] for r in con.execute("SELECT idx FROM classification WHERE dataset=? AND status='UNKNOWN' ORDER BY idx", (dataset,))] if which == "all" else [int(x) for x in which.split(",")]
        args = f"archive --width {width} --threads {threads} --k {K}"
        runner.create(con, name, dataset, 0, len(idx), [float(seconds)], args, idx, dataset in runner.HELD_OUT)
        e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    idx = json.loads(e["indices"])
    done = {r[0] for r in con.execute("SELECT idx FROM attempts WHERE experiment=?", (e["id"],))}
    commit, tool = runner.git_commit(), str(runner.ROOT / "build/archive")

    def one(i):
        deck = generate(dataset, i)
        t = subprocess.run(["nice", tool, str(seconds), str(width), str(threads), str(K), "12000000"], input=f"{i} {deck}\n", capture_output=True, text=True, check=True).stdout
        line = re.search(r"^LINE \d+ (.*)$", t, re.M)
        return i, deck, t.splitlines()[0], line and line.group(1).strip()

    n = won = 0
    with ThreadPoolExecutor(int(parallel)) as ex:
        for f in as_completed([ex.submit(one, i) for i in idx if i not in done]):
            i, deck, head, line = f.result()
            if line and (err := verify(deck, line)):
                raise SystemExit(f"deal {i}: line rejected by the Python checker: {err}")
            if " INVALID" in head:
                raise SystemExit(head)
            wall = float(re.search(r" s=([\d.]+)", head).group(1))
            with con:
                con.execute("INSERT OR IGNORE INTO deals VALUES(?,?,?,?,?)", (dataset, i, deck, e["generator"], e["ruleset"]))
                con.execute("INSERT INTO attempts(experiment,dataset,idx,stage,budget,status,verified,method,moves,solution,width,wall,note,git_commit) VALUES(?,?,?,0,?,?,?,'archive',?,?,?,?,?,?)",
                            (e["id"], dataset, i, float(seconds), "SOLVED" if line else "UNKNOWN", int(bool(line)), len(line.split()) if line else 0, line or "", int(width), wall, head.split(" s=", 1)[1], commit))
            n += 1
            won += bool(line)
            print(f"[{name}] {n}: {head}", flush=True)
    with con:
        con.execute("UPDATE experiments SET state='finished' WHERE id=?", (e["id"],))
    print(f"[{name}] won {won} of {n} attempted now")


if __name__ == "__main__":
    main(*sys.argv[1:])
