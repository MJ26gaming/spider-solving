"""Minimal final rank sets of all certificates, for every loss of the billion-deal screen (docs/blocking_ranks.md). python tools/rankfamilies.py INDICES OUT.csv [PROCS]"""
import collections
import csv
import multiprocessing
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "python"))
from spiderlab.blocking import R, cards, largest, valid  # noqa: E402
from spiderlab.blockranks import candidates, families, final  # noqa: E402
from spiderlab.xostream import deck  # noqa: E402

name = lambda S: "".join(R[r - 1] for r in S)


def one(i):
    c = cards(deck(i))
    G = largest(c, set(range(104)))
    B = final(c, G)
    assert all(b - a > 1 for a, b in zip(B, B[1:])) and 2 <= len(B) <= 7
    F = families(c, G)
    assert F and all(valid(c, t) for _, t in F)
    return i, name(B), " ".join(name(S) for S, _ in F), name(candidates(c, G)), min(sum(r < 13 for r in S) for S, _ in F)


if __name__ == "__main__":
    with multiprocessing.Pool(int(sys.argv[3]) if len(sys.argv) > 3 else 4) as p:
        rows = p.map(one, [int(l.split()[0]) for l in open(sys.argv[1])], 20)
    with open(sys.argv[2], "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["index", "ranks_of_greatest", "minimal_rank_sets", "candidate_ranks", "fewest_blocked_ranks"])
        w.writerows(rows)
    C = collections.Counter
    print(len(rows), "deals; fewest blocked ranks:", sorted(C(x[4] for x in rows).items()), "| ranks of greatest:", sorted(C(len(x[1]) for x in rows).items()))
    print("minimal sets per deal:", sorted(C(len(x[2].split()) for x in rows).items()), "| greatest is not minimal:", sum(x[1] not in x[2].split() for x in rows))
    for x in rows:
        if x[4] > 1 and len(x[2].split()[0]) > 2 or len(x[2].split()) > 1 or x[0] in (5125480807, 5365759901, 5391573013, 5906263545):
            print(*x[:4], sep=" | ")
