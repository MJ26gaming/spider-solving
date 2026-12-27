"""SQLite store. Attempts are append-only evidence; deal classifications are derived views."""
import pathlib
import sqlite3

ROOT = pathlib.Path(__file__).resolve().parents[2]
DEFAULT = ROOT / "data" / "spider.db"

SCHEMA = """
CREATE TABLE IF NOT EXISTS experiments(
  id INTEGER PRIMARY KEY, name TEXT UNIQUE NOT NULL, created TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ','now')),
  dataset TEXT NOT NULL, start INTEGER NOT NULL, count INTEGER NOT NULL, indices TEXT,
  budgets TEXT NOT NULL, solver_args TEXT NOT NULL, weights TEXT, git_commit TEXT, build TEXT, generator TEXT NOT NULL,
  ruleset TEXT NOT NULL, hardware TEXT, state TEXT NOT NULL DEFAULT 'new');
CREATE TABLE IF NOT EXISTS deals(
  dataset TEXT NOT NULL, idx INTEGER NOT NULL, deck TEXT NOT NULL, generator TEXT NOT NULL, ruleset TEXT NOT NULL,
  PRIMARY KEY(dataset, idx)) WITHOUT ROWID;
CREATE TABLE IF NOT EXISTS attempts(
  id INTEGER PRIMARY KEY, experiment INTEGER NOT NULL REFERENCES experiments(id), dataset TEXT NOT NULL, idx INTEGER NOT NULL,
  stage INTEGER NOT NULL, budget REAL NOT NULL, status TEXT NOT NULL
    CHECK(status IN ('SOLVED','PROVEN_UNSOLVABLE','UNKNOWN','ERROR')),
  verified INTEGER NOT NULL, method TEXT, moves INTEGER, solution TEXT, expanded INTEGER, generated INTEGER, duplicates INTEGER,
  tt_size INTEGER, peak_memory INTEGER, width INTEGER, beam_runs INTEGER, best_done INTEGER, deepest_stage INTEGER,
  wall REAL, cpu REAL, gpu REAL, joules REAL, note TEXT, git_commit TEXT, ts TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ','now')),
  UNIQUE(experiment, dataset, idx, stage), CHECK(status <> 'SOLVED' OR verified = 1));
CREATE INDEX IF NOT EXISTS attempts_deal ON attempts(dataset, idx);
CREATE TABLE IF NOT EXISTS sessions(
  id INTEGER PRIMARY KEY, experiment INTEGER NOT NULL, started TEXT, ended TEXT, workers INTEGER, wall REAL, cpu REAL, outcome TEXT);
CREATE TRIGGER IF NOT EXISTS attempts_no_update BEFORE UPDATE ON attempts BEGIN SELECT RAISE(ABORT,'attempts are immutable'); END;
CREATE TRIGGER IF NOT EXISTS attempts_no_delete BEFORE DELETE ON attempts BEGIN SELECT RAISE(ABORT,'attempts are immutable'); END;
CREATE VIEW IF NOT EXISTS classification AS
  SELECT dataset, idx, CASE WHEN SUM(status='SOLVED')>0 THEN 'SOLVED' WHEN SUM(status='PROVEN_UNSOLVABLE')>0 THEN 'PROVEN_UNSOLVABLE'
    ELSE 'UNKNOWN' END AS status, SUM(status='SOLVED')>0 AND SUM(status='PROVEN_UNSOLVABLE')>0 AS contradiction,
    COUNT(*) AS attempts, SUM(cpu) AS cpu, MAX(budget) AS max_budget, MAX(best_done) AS best_done
  FROM attempts GROUP BY dataset, idx;
"""


def connect(path=DEFAULT, readonly=False):
    path = pathlib.Path(path)
    if readonly:
        con = sqlite3.connect(f"file:{path}?mode=ro", uri=True, timeout=30, check_same_thread=False)
    else:
        path.parent.mkdir(parents=True, exist_ok=True)
        con = sqlite3.connect(path, timeout=30, check_same_thread=False)
        con.execute("PRAGMA journal_mode=WAL")
        con.execute("PRAGMA synchronous=NORMAL")
        con.executescript(SCHEMA)
        if "kind" not in {r[1] for r in con.execute("PRAGMA table_info(experiments)")}:
            con.execute("ALTER TABLE experiments ADD COLUMN kind TEXT NOT NULL DEFAULT 'development'")
            con.commit()
    con.row_factory = sqlite3.Row
    return con
