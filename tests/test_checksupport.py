"""The Python support rule on real winning lines: no position after the last stock row may be condemned. python tests/test_checksupport.py DB LINES [PROCS]"""
import pathlib
import sqlite3
import sys
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, str(pathlib.Path(__file__).parents[1] / "python"))
from spiderlab.checksupport import lost  # noqa: E402
from spiderlab.verify import R  # noqa: E402


def one(job):
    deck, line = job
    card = [(R.index(deck[i]) + 1, "CDHS".index(deck[i + 1])) for i in range(0, 208, 2)]
    col = [card[c:54:10] for c in range(10)]
    down = [len(x) - 1 for x in col]
    dealt = n = 0
    for m in line.split():
        if m == "D":
            for c in range(10):
                col[c].append(card[54 + 10 * dealt + c])
            dealt += 1
            touched = range(10)
        else:
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            col[t] += col[f][-q:]
            del col[f][-q:]
            touched = (f, t)
        for c in touched:
            x = col[c]
            if len(x) - down[c] >= 13 and all(x[-1 - i] == (i + 1, x[-1][1]) for i in range(13)):
                del x[-13:]
            if x and len(x) == down[c]:
                down[c] -= 1
        if dealt == 5:
            n += 1
            assert not lost(col), (deck, n)
    assert not any(col)
    return n


if __name__ == "__main__":
    con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro&immutable=1", uri=True)
    jobs = con.execute("SELECT deck,solution FROM attempts a JOIN deals d USING(dataset,idx) WHERE a.dataset='research' AND status='SOLVED' ORDER BY stage DESC, a.idx LIMIT ?", (int(sys.argv[2]),)).fetchall()
    with ProcessPoolExecutor(int(sys.argv[3]) if len(sys.argv) > 3 else 4) as ex:
        print(len(jobs), "winning lines,", sum(ex.map(one, jobs)), "positions after the last row, none condemned")
