"""python3 tests/test_python.py  (standard library only)"""
import pathlib
import random
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "python"))
from spiderlab import checkloss, db, stats, verify  # noqa: E402

SPIDER = str(ROOT / "build/spider")
R = verify.R


def spider(*a):
    return subprocess.run([SPIDER, *map(str, a)], capture_output=True, text=True, check=True).stdout


def winnable(deck, cols, tableau, king, goal):
    """Brute force over a reduced game. Columns are (hidden tuple, face-up tuple)."""
    c = [(R.index(deck[i]) + 1, deck[i + 1]) for i in range(0, len(deck), 2)]
    start = tuple((tuple(c[i] for i in range(k, tableau, cols))[:-1], (tuple(c[i] for i in range(k, tableau, cols))[-1],)) for k in range(cols))

    def tidy(col):
        h, u = col
        done = 0
        if len(u) >= king and all(u[-1 - i] == (i + 1, u[-1][1]) for i in range(king)):
            u, done = u[:-king], 1
        if not u and h:
            h, u = h[:-1], (h[-1],)
        return (h, u), done

    seen, todo = {(start, tableau, 0)}, [(start, tableau, 0)]
    while todo:
        t, at, done = todo.pop()
        if done == goal:
            return True
        nxt = []
        if at < len(c) and all(u for _, u in t):
            q = [tidy((h, u + (c[at + k],))) for k, (h, u) in enumerate(t)]
            nxt.append((tuple(x for x, _ in q), at + cols, done + sum(y for _, y in q)))
        for f, (h, u) in enumerate(t):
            for n in range(1, len(u) + 1):
                run = u[-n:]
                if any(run[i] != (run[0][0] - i, run[0][1]) for i in range(n)):
                    break
                for d, (h2, u2) in enumerate(t):
                    if d != f and (not u2 or u2[-1][0] == run[0][0] + 1):
                        a, x = tidy((h, u[:-n]))
                        b, y = tidy((h2, u2 + run))
                        s = list(t)
                        s[f], s[d] = a, b
                        nxt.append((tuple(s), at, done + x + y))
        for s in nxt:
            if s not in seen:
                seen.add(s)
                todo.append(s)
    return False


class Tests(unittest.TestCase):
    def test_generator_matches_cpp(self):
        for name in ("dev", "research-check"):
            for line in spider("generate", "--dataset", name, "--start", 1000, "--count", 50).splitlines():
                i, d = line.split()
                self.assertEqual(verify.generate(name, int(i)), d)

    def test_structural_proof_never_condemns_a_winnable_reduced_game(self):
        rng, proven, wins, checked = random.Random(4), 0, 0, 0
        for cols, tableau, king, suits in ((3, 9, 4, "CDH"), (4, 8, 4, "CDH"), (4, 12, 5, "CDHS"), (3, 6, 5, "CDH"), (5, 10, 5, "CDH")):
            for _ in range(6000):
                deck = [R[r] + s for s in suits for r in range(king)]
                rng.shuffle(deck)
                if (len(deck) - tableau) % cols:
                    raise AssertionError("bad shape")
                deck = "".join(deck)
                if verify.structural_loss(deck, cols, tableau, king):
                    proven += 1
                    self.assertFalse(winnable(deck, cols, tableau, king, len(suits)), deck)
                elif checked < 1500:
                    checked += 1
                    wins += winnable(deck, cols, tableau, king, len(suits))
        print(f"\nreduced games proven lost and confirmed by brute force: {proven}; of {checked} others {wins} winnable")
        self.assertGreater(proven, 1000)
        self.assertGreater(wins, 100)

    def test_known_losses(self):
        for game, want in ((1, False), (1748, True), (14934, True), (10957, False)):
            self.assertEqual(verify.structural_loss(spider("generate", "--dataset", "plspider", "--start", game).split()[1]), want)

    def test_exact_bounds(self):
        self.assertAlmostEqual(stats.lower_bound(1000, 1000), 0.05 ** (1 / 1000), 12)
        self.assertAlmostEqual(stats.upper_bound(0, 100), 1 - 0.05 ** 0.01, 12)
        self.assertAlmostEqual(stats.lower_bound(8, 10), 0.49310, 5)  # textbook value
        k, n = 9990, 10000  # defining property: P(X >= k | p = bound) = 0.05
        p = stats.lower_bound(k, n)
        import math
        tail = sum(math.exp(math.lgamma(n + 1) - math.lgamma(i + 1) - math.lgamma(n - i + 1) + i * math.log(p) + (n - i) * math.log(1 - p)) for i in range(k, n + 1))
        self.assertAlmostEqual(tail, 0.05, 6)
        self.assertEqual(stats.quantile([1, 2, 3], .5, censored=1), 2)
        self.assertIsNone(stats.quantile([1, 2, 3], .9, censored=1))

    def test_database_rejects_unverified_and_edits(self):
        import sqlite3
        with tempfile.TemporaryDirectory() as t:
            con = db.connect(pathlib.Path(t) / "x.db")
            con.execute("INSERT INTO experiments(name,dataset,start,count,budgets,solver_args,generator,ruleset) VALUES('a','dev',0,1,'[1]','','g','r')")
            ins = "INSERT INTO attempts(experiment,dataset,idx,stage,budget,status,verified) VALUES(1,'dev',0,0,1,?,?)"
            with self.assertRaises(sqlite3.IntegrityError):
                con.execute(ins, ("SOLVED", 0))
            con.execute(ins, ("UNKNOWN", 0))
            for q in ("UPDATE attempts SET status='SOLVED', verified=1", "DELETE FROM attempts"):
                with self.assertRaises(sqlite3.IntegrityError):
                    con.execute(q)
            con.close()

    LOST_459237 = "6C4S2D6D5D2C3H4S8S9SQCQS8C4D2HQD9C2C8H2S6C8HJCKH3C5S3CQSJHKCQH5C7H9D9D3D8C2D2H5CJC4DADTD2S7DKDKCTC6DKD7HAHAS3DQD7S4HTS7S3SQCAC6STCAC7D5HKSJHQH5H6H9H5DJS7CJD7CTHAD4H9HTHAS6S3SJS9CKSTS4C8D8SAHTD5S8DKH9S6H3H4CJD"
    LOST_813942 = "THTD7S2D9D4H8D6C8C3C4C5D2H8C8H6DJHJDTC2CTS4DAC2S2S3D8D5DAH5C3D2DQH8STCAD8S8H4H3HQS2C6S5H4CKD6HTD7D5CKCKSQH3S5SAS5HAD7CAS9C9C5SQCKHKC7CAHQDJS7HQSQDAC7H9H4S4D4S9HJC2HJC9S6HTSTHKS6S6CKH7DJH3H9DJD3SJS9S6D7SQC3CKD"

    def test_loss_by_enumeration(self):
        for deck in (self.LOST_459237, self.LOST_813942):
            self.assertFalse(verify.structural_loss(deck))  # needs the enumeration
            self.assertTrue(checkloss.check(deck, log=lambda *a, **k: None).startswith("LOST"))

    def test_enumeration_never_condemns_a_deal_that_opens(self):
        for i in range(12):
            self.assertTrue(checkloss.check(verify.generate("dev", i), log=lambda *a, **k: None).startswith("EVENT"))

    def test_two_versions_of_the_structural_rule_agree(self):
        rng, lost = random.Random(1), 0
        decks = [l.split()[2] for l in open(ROOT / "reports/shuffle/xo.txt") if l.startswith("structural")][:40]
        for d in decks * 3:
            c = [d[i:i + 2] for i in range(0, 208, 2)]
            for _ in range(rng.randint(0, 4)):
                i, j = rng.randrange(104), rng.randrange(104)
                c[i], c[j] = c[j], c[i]
            x = checkloss.stuck(*checkloss.parse("".join(c)))
            self.assertEqual(x, verify.structural_loss("".join(c)))
            lost += x
        self.assertTrue(20 < lost < 120)


if __name__ == "__main__":
    unittest.main()
