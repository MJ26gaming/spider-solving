"""From where on is a won deal easy? Beams started after the first k moves of each winning line. python tools/prefix_study.py OUT.csv WIDTH=STARTS:OUTPUT ...
STARTS: lines "id#k deck moves"; OUTPUT: JSON of gpubeam."""
import collections
import csv
import json
import statistics
import sys

V = {c: i + 1 for i, c in enumerate("A23456789TJQK")}


def states(deck, moves):
    """(rows dealt, face-down cards, empty columns, runs) after every move."""
    c = [(V[deck[i]], deck[i + 1]) for i in range(0, 208, 2)]
    col = [c[k:54:10] for k in range(10)]
    down = [len(x) - 1 for x in col]
    dealt = runs = 0
    for m in moves:
        ks = range(10)
        if m == "D":
            for k in ks:
                col[k].append(c[54 + 10 * dealt + k])
            dealt += 1
        else:
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            x = col[f][-q:]
            del col[f][-q:]
            col[t] += x
            ks = (f, t)
        for k in ks:
            x = col[k]
            if len(x) - down[k] >= 13 and all(x[-1 - i] == (1 + i, x[-1][1]) for i in range(13)):
                del x[-13:]
                runs += 1
            if x and len(x) == down[k]:
                down[k] -= 1
        yield dealt, sum(down), sum(not x for x in col), runs


info, res = {}, collections.defaultdict(dict)
for a in sys.argv[2:]:
    w, f = a.split("=")
    s, o = f.split(":")
    longest = {}
    for l in open(s):
        i, d, m = l.split()
        if len(m) > len(longest.get(i.split("#")[0], ("", ""))[1]):
            longest[i.split("#")[0]] = (d, m)
    for i, (d, m) in longest.items():
        for k, x in enumerate(states(d, m.split(",")), 1):
            info[i, k] = x
    for l in open(o):
        x = json.loads(l)
        i, k = x["id"].split("#")
        res[int(w)][i, int(k)] = x["status"] == "SOLVED"
W = sorted(res)
with open(sys.argv[1], "w", newline="") as f:
    g = csv.writer(f)
    g.writerow(["deal", "moves_played", "rows_dealt", "face_down", "empty_columns", "runs"] + [f"won_width_{w}" for w in W])
    for key in sorted({k for w in W for k in res[w]}):
        g.writerow([*key, *info[key], *[int(res[w][key]) if key in res[w] else "" for w in W]])


def table(name, f, order=None):
    print(f"\n| {name} | " + " | ".join(f"width {w:,}" for w in W) + " |\n|---|" + "---:|" * len(W))
    c = {w: collections.defaultdict(list) for w in W}
    for w in W:
        for k, v in res[w].items():
            c[w][f(k)].append(v)
    for b in sorted({b for w in W for b in c[w]}):
        print(f"| {b} | " + " | ".join(f"{100 * sum(c[w][b]) / len(c[w][b]):.0f}% of {len(c[w][b]):,}" if c[w][b] else "" for w in W) + " |")


table("moves played", lambda k: f"{(k[1] - 1) // 10 * 10 + 1:03d}-{(k[1] - 1) // 10 * 10 + 10:03d}" if k[1] <= 100 else "101+")
table("rows dealt", lambda k: info[k][0])
table("face-down cards", lambda k: f"{info[k][1] // 5 * 5:02d}-{info[k][1] // 5 * 5 + 4:02d}")
table("empty columns", lambda k: min(info[k][2], 3))
deals = sorted({k[0] for w in W for k in res[w]})
for w in W:
    first, rows = [], collections.Counter()
    for i in deals:
        ks = sorted(k for j, k in res[w] if j == i and res[w][j, k])
        if ks:
            first.append(ks[0])
            rows[info[i, ks[0]][0]] += 1
    q = statistics.quantiles(first, n=10) if len(first) > 1 else []
    print(f"width {w}: {len(first)} of {len(deals)} deals won from some prefix; earliest prefix 10/50/90%: {q[0]:.0f}/{q[4]:.0f}/{q[8]:.0f}; rows dealt there: {sorted(rows.items())}")
