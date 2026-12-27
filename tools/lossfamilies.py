"""Families of first-position losses by blocking set (docs/blocking_sets.md). python tools/lossfamilies.py INDICES(stream xo) OUT.csv [PROCS]
Each deal's largest certificate is found and checked; the family is read off from it."""
import collections
import csv
import multiprocessing
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "python"))
from spiderlab.blocking import cards, family, largest, valid  # noqa: E402
from spiderlab.xostream import deck  # noqa: E402


def one(i):
    c = cards(deck(i))
    t = largest(c, set(range(104)))
    return i, valid(c, t), family(c, t), t.count(6)


if __name__ == "__main__":
    with multiprocessing.Pool(int(sys.argv[3]) if len(sys.argv) > 3 else 3) as p:
        rows = p.map(one, [int(l.split()[0]) for l in open(sys.argv[1])], 20)
    assert all(x[1] for x in rows)
    with open(sys.argv[2], "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["index", "blocked_ranks", "kings_last", "temporary_locks_needed", "own_column", "cards_never_moving"])
        for i, _, x, n in rows:
            w.writerow([i, x["blocked"], x["kings"], int(x["late"]), int(x["own"]), n])
    C = collections.Counter
    print(len(rows), "certificates checked")
    print("blocked ranks, temporary locks, own-column exception:", sorted(C((len(x["blocked"]), x["late"], x["own"]) for _, _, x, _ in rows).items()))
    print("one blocked rank:", sorted(C(x["blocked"] for _, _, x, _ in rows if len(x["blocked"]) == 1).items()))
    print("columns ending in a king:", sorted(C(x["kings"] for _, _, x, _ in rows).items()))
