"""Local-only monitoring page. Standard library HTTP server bound to 127.0.0.1, read-only database access."""
import collections
import glob
import http.server
import json
import os
import pathlib
import urllib.parse

from . import db, stats

PAGE = (pathlib.Path(__file__).parent / "dashboard.html")
_last = {}


def cpu_util():
    v = list(map(int, open("/proc/stat").readline().split()[1:]))
    idle, total = v[3] + v[4], sum(v)
    pi, pt = _last.get("cpu", (idle, total - 1))
    _last["cpu"] = (idle, total)
    return round(100 * (1 - (idle - pi) / max(1, total - pt)), 1)


def resources():
    out = {"cpu_percent": cpu_util()}
    m = {l.split(":")[0]: int(l.split()[1]) for l in open("/proc/meminfo")}
    out["mem_used_gib"] = round((m["MemTotal"] - m["MemAvailable"]) / 2**20, 1)
    out["mem_total_gib"] = round(m["MemTotal"] / 2**20, 1)
    workers = rss = 0
    for p in glob.glob("/proc/[0-9]*/cmdline"):
        try:
            c = open(p).read().split("\0")
            if len(c) > 1 and c[0].endswith("/spider") and c[1] == "worker":
                workers += 1
                rss += int(open(p.replace("cmdline", "statm")).read().split()[1]) * os.sysconf("SC_PAGE_SIZE")
        except OSError:
            pass
    out["workers"], out["solver_rss_gib"] = workers, round(rss / 2**30, 2)
    for d in glob.glob("/sys/class/drm/card*/device/gpu_busy_percent"):
        b = os.path.dirname(d)
        out["gpu_percent"] = int(open(d).read())
        out["vram_used_gib"] = round(int(open(b + "/mem_info_vram_used").read()) / 2**30, 1)
        out["vram_total_gib"] = round(int(open(b + "/mem_info_vram_total").read()) / 2**30, 1)
    return out


def summary(con, name=None):
    exps = [dict(r) for r in con.execute("SELECT id,name,state,dataset,count,budgets,solver_args FROM experiments ORDER BY id DESC")]
    e = next((x for x in exps if x["name"] == name), exps[0] if exps else None)
    out = {"experiments": exps, "resources": resources(), "experiment": e}
    if not e:
        return out
    rows = con.execute("SELECT stage,budget,status,COUNT(*) n,SUM(cpu) cpu FROM attempts WHERE experiment=? GROUP BY stage,status", (e["id"],)).fetchall()
    st, budgets = collections.defaultdict(dict), json.loads(e["budgets"])
    for r in rows:
        st[r["stage"]][r["status"]] = r["n"]
    solved = sum(s.get("SOLVED", 0) for s in st.values())
    proven = sum(s.get("PROVEN_UNSOLVABLE", 0) for s in st.values())
    seen = sum(st.get(0, {}).values())
    stage = max(st) if st else 0
    curve, k = [], 0
    for i, b in enumerate(budgets):
        k += st.get(i, {}).get("SOLVED", 0)
        entered = sum(st.get(i, {}).values())
        curve.append({"budget": b, "attempted": entered, "solved": st.get(i, {}).get("SOLVED", 0), "cumulative": k})
    recent = con.execute("SELECT COUNT(*) n, SUM(status IN ('SOLVED','PROVEN_UNSOLVABLE')) k FROM attempts WHERE experiment=? AND ts>strftime('%Y-%m-%dT%H:%M:%SZ','now','-60 seconds')", (e["id"],)).fetchone()
    todo_stage = (e["count"] if stage == 0 else sum(st.get(stage - 1, {}).get(x, 0) for x in ("UNKNOWN", "ERROR"))) - sum(st.get(stage, {}).values())
    # Estimate: remaining jobs now, plus each later stage at this experiment's (or the previous stage's) failure ratio.
    eta = todo_stage / (recent["n"] / 60) if recent["n"] else None
    cpu = sum(r["cpu"] or 0 for r in rows)
    times = [r[0] for r in con.execute("SELECT wall FROM attempts WHERE experiment=? AND status='SOLVED' ORDER BY id DESC LIMIT 50000", (e["id"],))]
    hist = collections.Counter()
    for t in times:
        b = 0.001
        while b < t:
            b *= 2
        hist[b] += 1
    out.update(processed=seen, solved=solved, proven=proven, unknown=seen - solved - proven, stage=stage, queue=todo_stage, curve=curve,
               lower95=stats.lower_bound(solved, seen) if seen else None, upper95=stats.upper_bound(seen - proven, seen) if seen else None,
               per_minute=recent["n"], eta_stage_s=eta, cpu_hours=cpu / 3600, hist=sorted(hist.items()),
               hardest=[dict(r) for r in con.execute(
                   "SELECT dataset,idx,SUM(cpu) cpu,MAX(status='SOLVED') solved,MAX(best_done) best FROM attempts WHERE experiment=? GROUP BY idx HAVING SUM(status='PROVEN_UNSOLVABLE')=0 ORDER BY solved, cpu DESC LIMIT 25", (e["id"],))],
               comparison=[dict(r) for r in con.execute(
                   "SELECT e.name,e.solver_args args,e.dataset,COUNT(DISTINCT a.idx) deals,SUM(a.status='SOLVED') solved,SUM(a.cpu) cpu FROM experiments e JOIN attempts a ON a.experiment=e.id GROUP BY e.id ORDER BY e.id DESC LIMIT 30")])
    return out


def deal(con, dataset, idx):
    r = con.execute("SELECT deck FROM deals WHERE dataset=? AND idx=?", (dataset, idx)).fetchone()
    s = con.execute("SELECT solution FROM attempts WHERE dataset=? AND idx=? AND status='SOLVED' ORDER BY moves", (dataset, idx)).fetchone()
    return {"deck": r and r[0], "solution": s and s[0]}


class Handler(http.server.BaseHTTPRequestHandler):
    path_db = None

    def do_GET(self):
        u = urllib.parse.urlparse(self.path)
        q = {k: v[0] for k, v in urllib.parse.parse_qs(u.query).items()}
        code, kind = 200, "application/json"
        if u.path == "/":
            body, kind = PAGE.read_bytes(), "text/html; charset=utf-8"
        elif u.path in ("/api/summary", "/api/deal"):
            con = db.connect(self.path_db, True)
            try:
                body = json.dumps(summary(con, q.get("name")) if u.path.endswith("summary") else deal(con, q["dataset"], int(q["idx"]))).encode()
            except (KeyError, ValueError) as e:
                code, body = 400, json.dumps({"error": str(e)}).encode()
            finally:
                con.close()
        else:
            code, body = 404, b"{}"
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


def serve(path, port):
    Handler.path_db = path
    print(f"http://127.0.0.1:{port}/  (Ctrl-C to stop)", flush=True)
    try:
        http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler).serve_forever()
    except KeyboardInterrupt:
        pass
