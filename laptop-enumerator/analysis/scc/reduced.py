#!/usr/bin/env python3
"""Exhaustive check on reduced Spider games. Independent of the C++ engine.
Game: S suits x R ranks x D copies, C columns, some face down, STOCK rows of C cards. Rules as spider4-strict-v1 with R in place of K.
For every deal the whole reachable position graph is built (labelled columns, no canonicalisation), then:
  1 Tarjan SCCs == components of the single-move-reversible edges
  2 no SCC meets two classes; how many SCCs can one reachable class hold
  3 every irreversible move strictly raises (layer rank, -breaks)
  4 every exit other than a deal or a completion lifts a run starting at the source column's LAST FROZEN card
  5 winnability by backward induction on the condensation == winnability by brute force"""
import random, sys
sys.setrecursionlimit(10000)

def frozen_len(col, down):
    top = down + 1 if down else 0
    for j in range(len(col) - 1, down, -1):
        if col[j - 1][0] != col[j][0] + 1: top = j + 1; break
    return top
def breaks(pos):
    return sum(1 for col, down in pos[0] for j in range(down + 1, len(col)) if col[j - 1][0] != col[j][0] + 1)
def layer(pos): return (len(pos[1]), tuple(d for _, d in pos[0]), pos[2])
def key(pos): return (layer(pos), tuple(col[down:frozen_len(col, down)] for col, down in pos[0]))
def progress(pos):   # must never fall
    return (-len(pos[1]), -sum(len(c) for c, _ in pos[0]), -sum(d for _, d in pos[0]), -breaks(pos))

def settle(col, down, done, R):
    if len(col) - down >= R:
        t = col[-R:]
        if all(t[i][0] == R - 1 - i and t[i][1] == t[0][1] for i in range(R)):
            col = col[:-R]; done += [t[0][1]]
    if col and len(col) == down: down -= 1
    return col, down
def moves(pos, R):
    cols, stock, done = pos
    if stock and all(c for c, _ in cols):
        d = list(done); new = [settle(c + (stock[0][i],), dn, d, R) for i, (c, dn) in enumerate(cols)]
        yield ("deal",), (tuple(new), stock[1:], tuple(sorted(d)))
    for f, (cf, df) in enumerate(cols):
        for n in range(1, len(cf) - df + 1):
            run = cf[-n:]
            if n > 1 and not (run[0][1] == run[1][1] and run[0][0] == run[1][0] + 1): break
            for t, (ct, dt) in enumerate(cols):
                if t == f or (ct and ct[-1][0] != run[0][0] + 1): continue
                d = list(done); a = settle(cf[:-n], df, d, R); b = settle(ct + run, dt, d, R)
                new = list(cols); new[f] = a; new[t] = b
                yield ("move", f, t, n), (tuple(new), stock, tuple(sorted(d)))

def deal(rng, S, R, D, C, stock_rows, down):
    deck = [(r, s) for r in range(R) for s in range(S)] * D
    while True:
        rng.shuffle(deck)
        table = len(deck) - stock_rows * C
        cols = [[] for _ in range(C)]
        for i in range(table): cols[i % C].append(deck[i])
        stock = tuple(tuple(deck[table + k * C: table + (k + 1) * C]) for k in range(stock_rows))
        pos = []; ok = True
        for c in cols:
            d = min(down, max(0, len(c) - 1)); c, d2 = settle(tuple(c), d, [], R)
            ok &= len(c) == len(cols[len(pos)]); pos.append((c, d))
        if ok: return (tuple(pos), stock, ())

def graph(root, R, limit):
    ident = {root: 0}; nodes = [root]; edges = []; i = 0
    while i < len(nodes):
        out = []
        for mv, q in moves(nodes[i], R):
            if q not in ident:
                ident[q] = len(nodes); nodes.append(q)
                if len(nodes) > limit: return None
            out.append((mv, ident[q]))
        edges.append(out); i += 1
    return nodes, edges

def tarjan(edges):
    n = len(edges); index = [None] * n; low = [0] * n; on = [False] * n; st = []; comp = [None] * n; c = k = 0
    for s in range(n):
        if index[s] is not None: continue
        work = [(s, 0)]
        while work:
            v, i = work.pop()
            if i == 0: index[v] = low[v] = k; k += 1; st.append(v); on[v] = True
            for j in range(i, len(edges[v])):
                w = edges[v][j][1]
                if index[w] is None: work.append((v, j + 1)); work.append((w, 0)); break
                if on[w]: low[v] = min(low[v], index[w])
            else:
                if low[v] == index[v]:
                    while True:
                        w = st.pop(); on[w] = False; comp[w] = c
                        if w == v: break
                    c += 1
                if work: u = work[-1][0]; low[u] = min(low[u], low[v])
    return comp, c

def check(nodes, edges, R, S, D, tally):
    comp, nc = tarjan(edges)
    nxt = [set(w for _, w in e) for e in edges]
    parent = list(range(len(nodes)))
    def find(x):
        while parent[x] != x: parent[x] = parent[parent[x]]; x = parent[x]
        return x
    keys = [key(p) for p in nodes]
    for v, e in enumerate(edges):
        for mv, w in e:
            tally["edges"] += 1
            if v in nxt[w]:
                parent[find(v)] = find(w); assert progress(nodes[v]) == progress(nodes[w]) and keys[v] == keys[w], "reversible edge leaves its class"
            else:
                assert progress(nodes[w]) > progress(nodes[v]), "irreversible edge without progress: %r" % (nodes[v],)
                if mv[0] == "move":
                    _, f, t, n = mv; (cf, df), (cw, _) = nodes[v][0][f], nodes[w][0][f]
                    completed = len(nodes[w][2]) > len(nodes[v][2])
                    if not completed:
                        assert len(cf) - n == frozen_len(cf, df) - 1, "exit not at last frozen card: %r %r" % (mv, nodes[v])
    a, b = {}, {}
    for v in range(len(nodes)):
        a.setdefault(comp[v], set()).add(find(v)); b.setdefault(find(v), set()).add(comp[v])
    assert all(len(x) == 1 for x in a.values()) and all(len(x) == 1 for x in b.values()), "SCCs differ from reversible components"
    per = {}
    for v in range(len(nodes)): per.setdefault(keys[v], set()).add(comp[v])
    assert len({k for k in per for _ in per[k]}) <= nc and sum(len(x) for x in per.values()) == nc, "an SCC meets two classes"
    # winnability: Tarjan numbers components in reverse topological order
    total = S * D
    win = [False] * nc; members = [[] for _ in range(nc)]
    for v in range(len(nodes)): members[comp[v]].append(v)
    for c in range(nc):
        win[c] = any(len(nodes[v][2]) == total or any(comp[w] != c and win[comp[w]] for _, w in edges[v]) for v in members[c])
    back = [[] for _ in nodes]
    for v, e in enumerate(edges):
        for _, w in e: back[w].append(v)
    good = [len(p[2]) == total for p in nodes]; todo = [v for v in range(len(nodes)) if good[v]]
    while todo:
        w = todo.pop()
        for v in back[w]:
            if not good[v]: good[v] = True; todo.append(v)
    assert all(good[v] == win[comp[v]] for v in range(len(nodes))), "condensation winnability differs"
    tally["positions"] += len(nodes); tally["sccs"] += nc; tally["classes"] += len(per)
    tally["classes_with_several_sccs"] += sum(len(x) > 1 for x in per.values())
    tally["max_sccs_in_a_class"] = max(tally["max_sccs_in_a_class"], max(len(x) for x in per.values()))
    tally["won_root"] += good[0]
    for k, x in per.items():
        if len(x) > 1 and (tally["example"] is None or len(nodes) < tally["example"][0]):
            tally["example"] = (len(nodes), [nodes[members[c][0]] for c in sorted(x)[:2]], len(x))

GAMES = [(2,3,2,3,1,1), (2,4,1,3,0,1), (2,4,2,4,1,1), (4,3,1,4,1,1), (2,5,2,5,1,2), (4,4,1,4,1,1), (1,5,2,4,1,1), (3,4,2,5,1,2)]
tally = dict(deals=0, skipped=0, positions=0, edges=0, sccs=0, classes=0, classes_with_several_sccs=0, max_sccs_in_a_class=0, won_root=0, example=None)
rng = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
for g in GAMES:
    before = dict(tally)
    for _ in range(int(sys.argv[1])):
        got = graph(deal(rng, *g), g[1], 60000)
        if got is None: tally["skipped"] += 1; continue
        check(*got, g[1], g[0], g[2], tally); tally["deals"] += 1
    print("suits %d ranks %d copies %d columns %d stock %d down %d:" % g, {k: tally[k] - before[k] for k in ("deals", "positions", "sccs", "classes", "classes_with_several_sccs", "won_root")}, flush=True)
ex = tally.pop("example")
print("TOTAL", tally)
if ex:
    print("smallest graph with a class holding %d SCCs (%d positions). Two of its members, same class, different SCC:" % (ex[2], ex[0]))
    for p in ex[1]: print("  ", [("".join("%d%s" % (r + 1, "abcd"[s]) for r, s in c), d) for c, d in p[0]], "stock rows", len(p[1]))
print("ALL CHECKS PASSED")
