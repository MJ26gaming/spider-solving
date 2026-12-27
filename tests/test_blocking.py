"""Blocking sets (docs/blocking_sets.md): certificates for a sample of the billion-deal losses, agreement with the order rule, none for won deals, and damaged certificates are refused."""
import csv
import pathlib
import random
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "python"))
from spiderlab.blocking import cards, explain, largest, valid  # noqa: E402
from spiderlab.ordercheck import order_rule  # noqa: E402
from spiderlab.xostream import deck  # noqa: E402

ALL = set(range(104))
lost = [int(l) for l in open(root / "reports/order-screen/losses.txt")][::12]
g = random.Random(5)
for i in lost:
    c = cards(deck(i))
    t = largest(c, ALL)
    assert t and valid(c, t) and order_rule(deck(i)), i
    bad = [min(6, x + 1) if x < 6 else x for x in t]  # the largest certificate: locking anything longer must break it
    assert bad == t or not valid(c, bad), i
rand = [5 * 10**9 + g.randrange(10**9) for _ in range(2000)]
assert all((largest(cards(deck(i)), ALL) is not None) == order_rule(deck(i)) for i in rand)
won = [r["deck"] for r in csv.DictReader(open(root / "reports/open72/witnesses.csv")) if r["milestone"] == "W"]
assert all(largest(cards(d), ALL) is None for d in won)
d = next(l.split()[1] for l in open(root / "reports/open72/open72.txt") if l.startswith("266265 "))
assert explain(d) + "\n" == (root / "reports/open72/blocking_266265.txt").read_text()
print(f"blocking sets: {len(lost)} losses certified, {len(rand)} random deals agree, {len(won)} won deals without certificate")

# docs/blocking_ranks.md
from spiderlab.blockprob import by_listing, from_start, locked_from_start  # noqa: E402
from spiderlab.blockranks import SETS, families, final, realize, within  # noqa: E402

assert len(SETS) == 609
for S in SETS:
    if len(S) > 1:
        c, t = realize(S, g)
        assert valid(c, t) and final(c, t) == S and largest(c, ALL)
d = open(root / "reports/order-screen/six_needed.txt").readline().split()[1]
c = cards(d)
G = largest(c, ALL)
assert {S for S in SETS if within(c, G, S)} == {(1, 3, 5, 7, 9, 11), (1, 3, 5, 7, 9, 11, 13)} and order_rule(d)
n = 0
for i in lost[:60]:  # maximum of two certificates; both are thinned out at random first
    c = cards(deck(i))
    G = largest(c, ALL)
    two = []
    for _ in range(2):
        t = largest(c, {j for j in ALL if G[j] and g.random() < 0.995})
        if t:
            two.append(t)
    if len(two) == 2:
        n += 1
        assert valid(c, [max(a, b) for a, b in zip(*two)])
    F = families(c, G)
    assert F and all(valid(c, t) and final(c, t) == S for S, t in F)
for x, y, h, s in ((2, 1, [2, 2], 3), (3, 2, [3, 2], 3), (4, 2, [3, 3, 2], 2), (3, 3, [3, 3], 3)):
    assert by_listing(x, y, h, s) == from_start(x, y, h, s)
seen = sum(any(locked_from_start(cards(deck(int(l))), r) for r in range(1, 12)) for l in open(root / "reports/order-screen/losses.txt"))
assert seen == 281 and abs(11 * from_start() * 10**9 - 266.8) < 0.1
print(f"rank sets: 596 realized, six blocked ranks necessary in one deal, {n} maxima valid, exact probability confirmed on small decks")
