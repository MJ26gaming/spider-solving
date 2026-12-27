"""Persistent, resumable experiment scheduler: one solver process per worker, one deal per job."""
import collections
import hashlib
import json
import os
import pathlib
import platform
import queue
import shlex
import signal
import subprocess
import sys
import threading
import time

from . import db

ROOT = db.ROOT
SPIDER = ROOT / "build" / "spider"
HELD_OUT = {"research", "replication"}
SIZES = {"dev": 10_000, "train": 100_000, "validation": 10_000, "research": 1_000_000, "replication": 1_000_000}
FROZEN = ROOT / "configs" / "frozen_methodology.json"


def git_commit():
    r = subprocess.run(["git", "-C", str(ROOT), "describe", "--always", "--dirty", "--abbrev=12"], capture_output=True, text=True)
    return r.stdout.strip() or "unknown"


CODE = ("core", "gpu", "apps", "CMakeLists.txt", "python/spiderlab/runner.py", "python/spiderlab/db.py", "python/spiderlab/verify.py", "python/spiderlab/stats.py")


def code_id():
    """Git object ids of everything that produces or checks results; docs and reports may change freely."""
    dirty = subprocess.run(["git", "-C", str(ROOT), "status", "--porcelain", "--", *CODE], capture_output=True, text=True, check=True).stdout
    if dirty.strip():
        raise SystemExit("commit all solver changes first:\n" + dirty)
    return {p: subprocess.run(["git", "-C", str(ROOT), "rev-parse", f"HEAD:{p}"], capture_output=True, text=True, check=True).stdout.strip() for p in CODE}


def binary_id():
    return {n: hashlib.sha256((ROOT / n).read_bytes()).hexdigest() for n in ("build/spider", "build-gpu/gpubeam")}


def freeze(budgets, solver_args, count, states):
    if FROZEN.exists():
        raise SystemExit(f"already frozen: {FROZEN.read_text()}")
    hip = subprocess.run("hipconfig --version; hipcc --version | head -2; uname -r; pacman -Q rocm-core hip-runtime-amd", shell=True, capture_output=True, text=True).stdout.split("\n")
    FROZEN.write_text(json.dumps({"start": 0, "count": count, "budgets": budgets, "solver_args": solver_args, "states": states, "code": code_id(), "binaries": binary_id(),
                                  "git_commit": git_commit(), "toolchain": [x for x in hip if x], "frozen_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())}, indent=1) + "\n")
    print(FROZEN.read_text())


def check_frozen(dataset, start, count, budgets, solver_args, indices, states=None):
    """Held-out data may only be touched by exactly the frozen configuration, code and binaries."""
    if dataset not in HELD_OUT:
        return
    if not FROZEN.exists():
        raise SystemExit("held-out data is locked: configs/frozen_methodology.json does not exist (see docs/methodology.md)")
    f = json.loads(FROZEN.read_text())
    have = {"start": start, "count": count, "budgets": budgets, "solver_args": solver_args, "code": code_id(), "binaries": binary_id()}
    if states is not None:
        have["states"] = states
    wrong = [k for k, v in have.items() if f[k] != v]
    if wrong or indices is not None:
        raise SystemExit(f"differs from the frozen methodology in: {wrong or 'explicit deal list'}")


def hardware():
    cpu = next((l.split(":")[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name")), platform.processor())
    return json.dumps({"cpu": cpu, "threads": os.cpu_count(), "kernel": platform.release()})


def create(con, name, dataset, start, count, budgets, solver_args, indices=None, exploratory=False):
    if dataset in SIZES and start + count > SIZES[dataset] and indices is None:
        raise SystemExit(f"{dataset} has only {SIZES[dataset]} deals")
    commit, args = git_commit(), shlex.split(solver_args)
    weights = None
    if "--weights" in args:
        weights = pathlib.Path(args[args.index("--weights") + 1]).read_text()
    if exploratory:
        done = con.execute("SELECT 1 FROM experiments WHERE dataset=? AND kind='primary' AND state='finished'", (dataset,)).fetchone()
        if dataset in HELD_OUT and (not done or indices is None):
            raise SystemExit("exploratory work on held-out data needs a finished primary run and an explicit list of its unresolved deals")
    else:
        check_frozen(dataset, start, count, budgets, solver_args, indices)
    kind = "exploratory" if exploratory else "primary" if dataset in HELD_OUT else "development"
    info = json.loads(subprocess.run([str(SPIDER), "info"], capture_output=True, text=True, check=True).stdout)
    con.execute("INSERT INTO experiments(name,dataset,start,count,indices,budgets,solver_args,weights,git_commit,build,generator,ruleset,hardware,kind)"
                " VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
                (name, dataset, start, count, json.dumps(indices) if indices is not None else None, json.dumps(budgets), solver_args,
                 weights, commit, info["build"], info["generator"], info["ruleset"], hardware(), kind))
    con.commit()


class Worker(threading.Thread):
    """Feeds one solver subprocess. A crash is recorded as ERROR for that job and the process restarted."""

    def __init__(self, args, jobs, results, nice):
        super().__init__(daemon=True)
        self.args, self.jobs, self.results, self.nice, self.proc = args, jobs, results, nice, None

    def spawn(self):
        self.proc = subprocess.Popen(["nice", "-n", str(self.nice), str(SPIDER), "worker", *self.args], stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, text=True, bufsize=1, start_new_session=True)

    def run(self):
        self.spawn()
        while (job := self.jobs.get()) is not None:
            idx, deck, budget = job
            try:
                self.proc.stdin.write(f"{idx} {deck} {budget}\n")
                self.proc.stdin.flush()
                line = self.proc.stdout.readline()
                r = json.loads(line)
            except (OSError, ValueError) as e:
                self.proc.kill()
                r = {"id": str(idx), "status": "ERROR", "verified": False, "note": f"worker died: {e}"}
                self.spawn()
            self.results.put((idx, deck, budget, r))
        self.proc.stdin.close()
        self.proc.wait()


def decks(dataset, indices):
    """Generate decks lazily in contiguous blocks."""
    i = 0
    while i < len(indices):
        j = i
        while j + 1 < len(indices) and indices[j + 1] == indices[j] + 1 and j - i < 4095:
            j += 1
        out = subprocess.run([str(SPIDER), "generate", "--dataset", dataset, "--start", str(indices[i]), "--count", str(j - i + 1)],
                             capture_output=True, text=True, check=True).stdout
        for line in out.splitlines():
            k, d = line.split()
            yield int(k), d
        i = j + 1


INSERT = """INSERT OR IGNORE INTO attempts(experiment,dataset,idx,stage,budget,status,verified,method,moves,solution,expanded,generated,
duplicates,tt_size,peak_memory,width,beam_runs,best_done,deepest_stage,wall,cpu,note,git_commit) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)"""


def run(path, name, workers=8, memory_mb=1024, nice=15, wall_limit=None, max_stage=None, quiet=False):
    if workers * memory_mb > 24 * 1024:
        raise SystemExit("workers * memory-mb exceeds the 24 GiB project limit")
    con = db.connect(path)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    if not e:
        raise SystemExit(f"no experiment {name}")
    if e["kind"] == "primary":
        check_frozen(e["dataset"], e["start"], e["count"], json.loads(e["budgets"]), e["solver_args"], e["indices"])
    con.execute("UPDATE experiments SET state='running' WHERE id=?", (e["id"],))
    sess = con.execute("INSERT INTO sessions(experiment,started,workers,outcome) VALUES(?,strftime('%Y-%m-%dT%H:%M:%SZ','now'),?,'running')",
                       (e["id"], workers)).lastrowid
    con.commit()
    commit, t0, cpu, halt = git_commit(), time.time(), 0.0, []
    for s in (signal.SIGINT, signal.SIGTERM):
        signal.signal(s, lambda *_: halt.append("interrupted"))
    jobs, results = queue.Queue(), queue.Queue()
    args = shlex.split(e["solver_args"]) + ["--memory-mb", str(memory_mb)]
    pool = [Worker(args, jobs, results, nice) for _ in range(workers)]
    for w in pool:
        w.start()
    indices = json.loads(e["indices"]) if e["indices"] else range(e["start"], e["start"] + e["count"])
    outcome = "finished"
    for stage, budget in enumerate(json.loads(e["budgets"])):
        if max_stage is not None and stage > max_stage:
            outcome = "paused"
            break
        # Skip deals settled at an earlier stage and jobs already done (idempotent resume).
        skip = {r[0] for r in con.execute("SELECT idx FROM attempts WHERE experiment=? AND (stage=? OR (stage<? AND status IN ('SOLVED','PROVEN_UNSOLVABLE')))",
                                          (e["id"], stage, stage))}
        todo = [i for i in indices if i not in skip]
        if not todo:
            continue
        source, inflight, finished, tally, last, exhausted = decks(e["dataset"], todo), 0, 0, collections.Counter(), time.time(), False
        while True:
            while not exhausted and not halt and inflight < workers * 2:
                try:
                    i, d = next(source)
                except StopIteration:
                    exhausted = True
                    break
                con.execute("INSERT OR IGNORE INTO deals VALUES(?,?,?,?,?)", (e["dataset"], i, d, e["generator"], e["ruleset"]))
                inflight += 1
                jobs.put((i, d, budget))
            if inflight == 0:
                break
            try:
                i, d, b, r = results.get(timeout=1)
            except queue.Empty:
                r = None
            if r is not None:
                inflight -= 1
                finished += 1
                cpu += r.get("cpu", 0)
                tally[r["status"]] += 1
                if r["status"] != "INTERRUPTED":  # interrupted work is simply redone
                    con.execute(INSERT, (e["id"], e["dataset"], i, stage, b, r["status"], int(r["verified"]), r.get("method"), r.get("moves"),
                                         r.get("solution") or None, *(r.get(k) for k in ("expanded", "generated", "duplicates", "tt_size", "peak_memory",
                                         "width", "attempts", "best_done", "stage", "wall", "cpu", "note")), commit))
            if time.time() - last > 5 or inflight == 0:
                con.commit()
                last = time.time()
                if con.execute("SELECT state FROM experiments WHERE id=?", (e["id"],)).fetchone()[0] == "pausing":
                    halt.append("paused")
                if wall_limit and time.time() - t0 > wall_limit:
                    halt.append("wall limit")
                if not quiet:
                    print(f"[{name}] stage {stage} ({budget}s) {finished}/{len(todo)} {dict(tally)} elapsed={time.time() - t0:.0f}s", flush=True)
        con.commit()
        if halt:
            outcome = halt[0]
            break
    for _ in pool:
        jobs.put(None)
    for w in pool:
        w.join()
    con.execute("UPDATE experiments SET state=? WHERE id=?", (outcome if outcome == "finished" else "paused", e["id"]))
    con.execute("UPDATE sessions SET ended=strftime('%Y-%m-%dT%H:%M:%SZ','now'), wall=?, cpu=?, outcome=? WHERE id=?", (time.time() - t0, cpu, outcome, sess))
    con.commit()
    if not quiet:
        print(f"[{name}] {outcome} wall={time.time() - t0:.1f}s cpu={cpu:.1f}s", file=sys.stderr)


def run_gpu(path, name, slots_total=1 << 19, wall_limit=None):
    """Run a 'gpubeam' experiment: each stage is one beam width, applied to the deals still unresolved."""
    con = db.connect(path)
    e = con.execute("SELECT * FROM experiments WHERE name=?", (name,)).fetchone()
    if not e or not e["solver_args"].startswith("gpubeam"):
        raise SystemExit(f"no GPU experiment {name}")
    if e["kind"] == "primary":
        check_frozen(e["dataset"], e["start"], e["count"], json.loads(e["budgets"]), e["solver_args"], e["indices"], slots_total)
    con.execute("UPDATE experiments SET state='running' WHERE id=?", (e["id"],))
    sess = con.execute("INSERT INTO sessions(experiment,started,workers,outcome) VALUES(?,strftime('%Y-%m-%dT%H:%M:%SZ','now'),1,'running')", (e["id"],)).lastrowid
    con.commit()
    commit, t0, halt = git_commit(), time.time(), []
    for s in (signal.SIGINT, signal.SIGTERM):
        signal.signal(s, lambda *_: halt.append("interrupted"))
    indices = json.loads(e["indices"]) if e["indices"] else range(e["start"], e["start"] + e["count"])
    for stage, width in enumerate(json.loads(e["budgets"])):
        skip = {r[0] for r in con.execute("SELECT idx FROM attempts WHERE experiment=? AND (stage=? OR (stage<? AND status IN ('SOLVED','PROVEN_UNSOLVABLE')))", (e["id"], stage, stage))}
        todo = [i for i in indices if i not in skip]
        if not todo or halt:
            continue
        slots = max(1, slots_total // int(width))
        proc = subprocess.Popen([str(ROOT / "build-gpu/gpubeam"), "--width", str(int(width)), "--slots", str(slots), *shlex.split(e["solver_args"])[1:]],
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, start_new_session=True)
        source, finished, tally = decks(e["dataset"], todo), 0, collections.Counter()
        while finished < len(todo) and not halt:
            batch = [x for _, x in zip(range(slots), source)]
            proc.stdin.write("".join(f"{i} {d}\n" for i, d in batch))
            proc.stdin.flush()
            if len(batch) < slots:
                proc.stdin.close()
            for i, d in batch:
                line = proc.stdout.readline()
                if not line:
                    raise SystemExit("gpubeam stopped unexpectedly; completed batches are saved, resume to continue")
                r = json.loads(line)
                if int(r["id"]) != i:
                    raise SystemExit(f"result order mismatch: sent {i}, got {r['id']}")
                con.execute("INSERT OR IGNORE INTO deals VALUES(?,?,?,?,?)", (e["dataset"], i, d, e["generator"], e["ruleset"]))
                con.execute("INSERT OR IGNORE INTO attempts(experiment,dataset,idx,stage,budget,status,verified,method,moves,solution,width,best_done,deepest_stage,wall,gpu,note,git_commit)"
                            " VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)", (e["id"], e["dataset"], i, stage, width, r["status"], int(r["verified"]), r["method"], r["moves"], r["solution"] or None,
                                                                    r["width"], r["best_done"], r["stage"], r["wall"], r["gpu"], r["note"] or None, commit))
                tally[r["status"]] += 1
            con.commit()
            finished += len(batch)
            print(f"[{name}] width {width}: {finished}/{len(todo)} {dict(tally)} elapsed={time.time() - t0:.0f}s", flush=True)
            if con.execute("SELECT state FROM experiments WHERE id=?", (e["id"],)).fetchone()[0] == "pausing":
                halt.append("paused")
            if wall_limit and time.time() - t0 > wall_limit:
                halt.append("wall limit")
        if not proc.stdin.closed:
            proc.stdin.close()
        proc.wait()
    outcome = halt[0] if halt else "finished"
    con.execute("UPDATE experiments SET state=? WHERE id=?", ("paused" if halt else "finished", e["id"]))
    con.execute("UPDATE sessions SET ended=strftime('%Y-%m-%dT%H:%M:%SZ','now'), wall=?, outcome=? WHERE id=?", (time.time() - t0, outcome, sess))
    con.commit()
    print(f"[{name}] {outcome} wall={time.time() - t0:.1f}s")
