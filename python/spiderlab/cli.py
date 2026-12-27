"""spiderlab command line. Run as: python3 -m spiderlab <command> (PYTHONPATH=python)."""
import argparse
import csv
import json
import subprocess
import sys

from . import db, runner


def fetch_deal(con, dataset, idx):
    r = con.execute("SELECT deck FROM deals WHERE dataset=? AND idx=?", (dataset, idx)).fetchone()
    return r[0] if r else next(runner.decks(dataset, [idx]))[1]


def check_chunk(rows):
    from .verify import generate, verify
    bad = []
    for dataset, idx, deck, solution in rows:
        if dataset != "plspider" and generate(dataset, idx) != deck:
            bad.append((dataset, idx, "stored deck differs from the generator"))
        elif err := verify(deck, solution):
            bad.append((dataset, idx, err))
    return len(rows), bad


def main():
    p = argparse.ArgumentParser(prog="spiderlab")
    p.add_argument("--db", default=str(db.DEFAULT))
    s = p.add_subparsers(dest="cmd", required=True)

    def runopts(q):
        q.add_argument("--workers", type=int, default=8)
        q.add_argument("--memory-mb", type=int, default=1024)
        q.add_argument("--nice", type=int, default=15)
        q.add_argument("--wall-limit", type=float, help="stop gracefully after this many seconds")
        q.add_argument("--max-stage", type=int)

    q = s.add_parser("start", help="create and run an experiment")
    q.add_argument("name"); q.add_argument("--dataset", default="dev"); q.add_argument("--start", type=int, default=0)
    q.add_argument("--count", type=int, default=100); q.add_argument("--budgets", default="0.1,1,10,60")
    q.add_argument("--solver-args", default="--algo portfolio"); runopts(q)
    q = s.add_parser("resume", help="continue an experiment exactly where it stopped"); q.add_argument("name"); runopts(q)
    q = s.add_parser("pause", help="ask a running experiment to stop after in-flight deals"); q.add_argument("name")
    q = s.add_parser("retry", help="new experiment over a dataset's unresolved deals"); q.add_argument("name"); q.add_argument("--dataset", default="dev")
    q.add_argument("--budgets", default="600"); q.add_argument("--solver-args", default="--algo portfolio"); runopts(q)
    q = s.add_parser("gpu", help="create (or, with no --count, resume) a GPU beam experiment; budgets are beam widths"); q.add_argument("name")
    q.add_argument("--dataset", default="dev"); q.add_argument("--start", type=int, default=0); q.add_argument("--count", type=int)
    q.add_argument("--exploratory", action="store_true", help="post-study work on a held-out dataset's unresolved deals"); q.add_argument("--unresolved", action="store_true", help="take the dataset's unresolved deals"); q.add_argument("--widths", default="1000,8000")
    q.add_argument("--solver-args", default=""); q.add_argument("--states", type=int, default=1 << 19, help="total beam states held on the GPU"); q.add_argument("--wall-limit", type=float)
    q = s.add_parser("freeze", help="fix the methodology and unlock the held-out datasets for exactly this configuration")
    q.add_argument("--widths"); q.add_argument("--budgets"); q.add_argument("--solver-args", default=""); q.add_argument("--count", type=int, default=1_000_000); q.add_argument("--states", type=int, default=1 << 19)
    s.add_parser("list", help="experiments and progress")
    q = s.add_parser("unresolved", help="persistent queue of unresolved deals"); q.add_argument("--dataset", default="dev"); q.add_argument("--show", type=int, default=0)
    q = s.add_parser("verify", help="re-verify every stored solution with the Python verifier"); q.add_argument("--dataset"); q.add_argument("--limit", type=int, default=-1); q.add_argument("--workers", type=int, default=8)
    q = s.add_parser("replay", help="print a stored solution move by move"); q.add_argument("dataset"); q.add_argument("idx", type=int)
    q = s.add_parser("export", help="attempts of an experiment as CSV"); q.add_argument("name"); q.add_argument("out")
    q = s.add_parser("report", help="Markdown report with CSVs and plots"); q.add_argument("name"); q.add_argument("--out", required=True)
    q = s.add_parser("dashboard", help="local monitoring page"); q.add_argument("--port", type=int, default=8765)
    a = p.parse_args()

    if a.cmd in ("start", "resume", "retry"):
        con = db.connect(a.db)
        if a.cmd != "resume":
            idx = None
            if a.cmd == "retry":
                idx = [r[0] for r in con.execute("SELECT idx FROM classification WHERE dataset=? AND status='UNKNOWN' ORDER BY idx", (a.dataset,))]
                print(f"{len(idx)} unresolved deals")
            runner.create(con, a.name, a.dataset, 0 if idx is not None else a.start, len(idx) if idx is not None else a.count,
                          [float(b) for b in a.budgets.split(",")], a.solver_args, idx)
        con.close()
        runner.run(a.db, a.name, a.workers, a.memory_mb, a.nice, a.wall_limit, a.max_stage)
    elif a.cmd == "gpu":
        if a.count or a.unresolved:
            con, idx = db.connect(a.db), None
            if a.unresolved:
                idx = [r[0] for r in con.execute("SELECT idx FROM classification WHERE dataset=? AND status='UNKNOWN' ORDER BY idx", (a.dataset,))]
            runner.create(con, a.name, a.dataset, a.start if idx is None else 0, a.count if idx is None else len(idx), [int(w) for w in a.widths.split(",")],
                          ("gpubeam " + a.solver_args).strip(), idx, a.exploratory)
            con.close()
        runner.run_gpu(a.db, a.name, a.states, a.wall_limit)
    elif a.cmd == "freeze":
        if bool(a.widths) == bool(a.budgets):
            sys.exit("give either --widths (GPU) or --budgets (CPU)")
        if a.widths:
            runner.freeze([int(w) for w in a.widths.split(",")], ("gpubeam " + a.solver_args).strip(), a.count, a.states)
        else:
            runner.freeze([float(b) for b in a.budgets.split(",")], a.solver_args or "--algo portfolio", a.count, None)
    elif a.cmd == "pause":
        con = db.connect(a.db)
        con.execute("UPDATE experiments SET state='pausing' WHERE name=? AND state='running'", (a.name,))
        con.commit()
    elif a.cmd == "list":
        for r in db.connect(a.db, True).execute("SELECT name,state,dataset,count,(SELECT COUNT(DISTINCT idx) FROM attempts WHERE experiment=e.id) seen,"
                "(SELECT COUNT(*) FROM attempts WHERE experiment=e.id AND status='SOLVED') solved, budgets, solver_args FROM experiments e"):
            print(dict(r))
    elif a.cmd == "unresolved":
        con = db.connect(a.db, True)
        for r in con.execute("SELECT * FROM classification WHERE dataset=? AND status='UNKNOWN' ORDER BY cpu DESC", (a.dataset,)).fetchall():
            print(r["idx"], f"attempts={r['attempts']} cpu={r['cpu'] or 0:.1f}s max_budget={r['max_budget']} best_done={r['best_done']}")
            if a.show:
                subprocess.run([str(runner.SPIDER), "show", "--deck", fetch_deal(con, a.dataset, r["idx"])], check=True)
    elif a.cmd == "verify":
        from concurrent.futures import ProcessPoolExecutor
        con, n, bad = db.connect(a.db, True), 0, 0
        cur = con.execute("SELECT a.dataset,a.idx,deck,solution FROM attempts a JOIN deals d USING(dataset,idx) WHERE status='SOLVED'"
                          + (" AND a.dataset=?" if a.dataset else "") + " LIMIT ?", ((a.dataset,) if a.dataset else ()) + (a.limit,))
        chunks = iter(lambda: [tuple(r) for r in cur.fetchmany(2000)], [])
        with ProcessPoolExecutor(a.workers) as ex:
            while batch := [c for _, c in zip(range(a.workers * 4), chunks)]:
                for size, errors in ex.map(check_chunk, batch):
                    n += size
                    bad += len(errors)
                    for e in errors:
                        print(*e)
        print(f"verified {n} solutions (deck regenerated from its index, line replayed), {bad} invalid")
        sys.exit(bool(bad))
    elif a.cmd == "replay":
        con = db.connect(a.db, True)
        r = con.execute("SELECT solution FROM attempts WHERE dataset=? AND idx=? AND status='SOLVED' ORDER BY moves", (a.dataset, a.idx)).fetchone()
        if not r:
            sys.exit("no stored solution")
        subprocess.run([str(runner.SPIDER), "replay", "--deck", fetch_deal(con, a.dataset, a.idx), "--solution", r[0]], check=True)
    elif a.cmd == "export":
        cur = db.connect(a.db, True).execute("SELECT a.* FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.name=? ORDER BY a.id", (a.name,))
        with open(a.out, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow([c[0] for c in cur.description])
            w.writerows(cur)
    elif a.cmd == "report":
        from .report import build
        build(a.db, a.name, a.out)
    elif a.cmd == "dashboard":
        from .dashboard import serve
        serve(a.db, a.port)


if __name__ == "__main__":
    main()
