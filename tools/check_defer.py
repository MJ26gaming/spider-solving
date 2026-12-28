"""Independent replay of tools/defer: python tools/check_defer.py INPUT OUTPUT. Own simulator; the run named by the input stays on the table, every later completed run leaves at once."""
import sys

R = "A23456789TJQK"


def play(deck, prefix, losing, after):
    c = [(R.index(deck[i]) + 1, deck[i + 1]) for i in range(0, 208, 2)]
    col = [[] for _ in range(10)]
    for i in range(54):
        col[i % 10].append(c[i])
    down = [len(x) - 1 for x in col]
    stock, done = c[54:], 0

    def finish(k):
        nonlocal done
        x = col[k]
        if len(x) - down[k] >= 13 and all(x[-13 + j] == (13 - j, x[-1][1]) for j in range(13)):
            del x[-13:]
            done += 1
            if x and down[k] == len(x):
                down[k] -= 1

    for n, m in enumerate(prefix + [losing] + after):
        if m == "D":
            assert all(col) and stock
            for k in range(10):
                col[k].append(stock.pop(0))
            for k in range(10):
                finish(k)
            continue
        a, b, q = int(m[0]), int(m[1]), int(m[2], 16)
        run = col[a][-q:]
        assert a != b and len(col[a]) - down[a] >= q and all(run[j] == (run[0][0] - j, run[0][1]) for j in range(q)), (n, m)
        assert not col[b] or col[b][-1][0] == run[0][0] + 1, (n, m)
        del col[a][-q:]
        col[b] += run
        if col[a] and down[a] == len(col[a]):
            down[a] -= 1
        before = done
        if n != len(prefix):
            finish(b)
        else:
            assert len(col[b]) >= 13 and all(col[b][-13 + j] == (13 - j, col[b][-1][1]) for j in range(13)), "no run completed"
        assert done >= before
    return done == 8


I = [l.split() for l in open(sys.argv[1])]
O = [l.rstrip("\n").split("\t") for l in open(sys.argv[2])]
won = 0
for i, o in zip(I, O):
    assert i[0] == o[0]
    if o[5] == "SOLVED":
        assert play(i[1], i[3:], i[2], o[6].split()), o[:3]
        won += 1
print(len(O), "variants,", won, "won, all replayed")
