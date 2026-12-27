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
