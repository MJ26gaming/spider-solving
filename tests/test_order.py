"""The Python order rule: condemns the known losses it should, never a deal with a stored winning line. python tests/test_order.py"""
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "python"))
from spiderlab.ordercheck import order_rule  # noqa: E402

deck = dict(l.split() for l in open(root / "reports/open72/open72.txt"))
assert order_rule(deck["266265"])
won = [l.split("\t")[0] for l in open(root / "reports/replication-open/wins.txt")]
won += [r[5] for r in (l.rstrip("\n").split(",") for l in open(root / "reports/open72/witnesses.csv")) if r[1] == "W"]
bad = [d for d in won if order_rule(d)]
print(f"order rule: 266265 condemned; {len(won)} won deals, {len(bad)} condemned")
sys.exit(1 if bad else 0)
