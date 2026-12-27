"""When does each stored winning line first empty a column? python -m spiderlab.events DB EXPERIMENT OUT.csv [workers]

Replays every line. Columns: index, width, moves, stage and move number of the first event (emptied column or finished run),
hidden cards left then, most columns empty at once before the last run, stage of the first two simultaneous empty columns (9: never)."""
import csv
import sys
from concurrent.futures import ProcessPoolExecutor

from . import db
from .verify import R

V = {r: i for i, r in enumerate(R, 1)}


def scan(row):
    idx, width, deck, line = row
    c = [V[deck[i]] * 4 + "CDHS".index(deck[i + 1]) for i in range(0, 208, 2)]  # consecutive cards of a suit differ by 4
    down = [c[k:54:10] for k in range(10)]
    up = [[x.pop()] for x in down]
    stage = runs = 0
    first = two = None
    most = 0
    mv = line.split()
    for n, m in enumerate(mv, 1):
        if m == "D":
            for k in range(10):
                up[k].append(c[54 + 10 * stage + k])
            stage += 1
            touched = range(10)
        else:
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            x = up[f][-q:]
            del up[f][-q:]
            up[t] += x
            touched = (f, t)
        event = False
        for k in touched:
            u = up[k]
            if len(u) >= 13 and u[-1] // 4 == 1 and all(a - b == 4 for a, b in zip(u[-13:], u[-12:])):
                del u[-13:]
                runs += 1
                event = True
            if not u and down[k]:
                u.append(down[k].pop())
        e = 10 - sum(map(bool, up))
        if first is None and (event or e):
            first = (stage, n, sum(map(len, down)))
        if two is None and e >= 2:
            two = stage
        if runs < 7:
            most = max(most, e)
    assert runs == 8 and not any(up), idx
    return idx, width, len(mv), *first, most, 9 if two is None else two


def chunk(rows):
    return [scan(r) for r in rows]


def main(path, name, out, workers=7):
    con = db.connect(path, True)
    cur = con.execute("SELECT a.idx,a.width,d.deck,a.solution FROM attempts a JOIN deals d USING(dataset,idx) JOIN experiments e ON e.id=a.experiment WHERE e.name=? AND a.status='SOLVED'", (name,))
    chunks = iter(lambda: [tuple(r) for r in cur.fetchmany(2000)], [])
    n = 0
    with ProcessPoolExecutor(int(workers)) as ex, open(out, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["index", "width", "moves", "first_event_stage", "first_event_move", "hidden_left", "most_empty", "two_empty_stage"])
        while batch := [c for _, c in zip(range(int(workers) * 4), chunks)]:
            for rows in ex.map(chunk, batch):
                w.writerows(rows)
                n += len(rows)
    print(f"{n} lines replayed")


if __name__ == "__main__":
    main(*sys.argv[1:])
