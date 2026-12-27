"""Random play of deals that the dead-stock lemma calls lost: after the first stock row there must never be a legal move other than dealing. python tests/test_deadstock.py DEALS.txt PLAYS"""
import pathlib
import random
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parents[1] / "python"))
from spiderlab.deadstock import dead  # noqa: E402
from spiderlab.verify import R  # noqa: E402

g = random.Random(1)
total = after = events = 0
for line in open(sys.argv[1]):
    name, deck = line.split()
    assert dead(deck)
    card = [(R.index(deck[i]) + 1, deck[i + 1]) for i in range(0, 208, 2)]
    for _ in range(int(sys.argv[2])):
        col = [card[c:54:10] for c in range(10)]
        down = [len(x) - 1 for x in col]
        dealt = steps = 0
        event = False

        def tidy():
            for c, x in enumerate(col):
                if len(x) - down[c] >= 13 and all(x[-1 - i] == (i + 1, x[-1][1]) for i in range(13)):
                    del x[-13:]
                if x and len(x) == down[c]:
                    down[c] -= 1
        while True:
            moves = []
            for f, x in enumerate(col):
                n = 1
                while x and n <= len(x) - down[f]:
                    if n > 1 and x[-n] != (x[-n + 1][0] + 1, x[-1][1]):
                        break
                    for t, y in enumerate(col):
                        if t != f and (y[-1][0] == x[-n][0] + 1 if y else n < len(x)):
                            moves.append((f, t, n))
                    n += 1
            if dealt:
                assert not moves, (name, dealt, moves)
                after += 1
                if dealt == 5:
                    break
            if moves and steps < 400 and g.random() > .01:
                f, t, n = g.choice(moves)
                col[t] += col[f][-n:]
                del col[f][-n:]
                tidy()
                event |= not all(col)
                steps += 1
            elif all(col):
                for c in range(10):
                    col[c].append(card[54 + 10 * dealt + c])
                dealt += 1
                tidy()
            elif moves:
                f, t, n = g.choice(moves)
                col[t] += col[f][-n:]
                del col[f][-n:]
                tidy()
            else:
                break
        total += 1
        events += event
print(f"{total} random games, {events} emptied a column, {after} positions after a stock row, none with a move")
