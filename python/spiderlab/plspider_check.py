"""Replay plspider's published wins with optional (explicit) removal of finished sequences.

Independent Python implementation. Shows which wins need the relaxed rule in which a finished
sequence may stay on the table; the study's strict ruleset removes it immediately.
"""
import re
import subprocess
import sys

COLMAP = [0, 4, 5, 1, 6, 7, 2, 8, 9, 3]
RANK = {c: i for i, c in enumerate("A23456789TJQK", 1)}


def replay(deck, tokens, automatic):
    cards = [(RANK[deck[i]], deck[i + 1]) for i in range(0, 208, 2)]
    col = [[] for _ in range(10)]
    for i in range(54):
        col[i % 10].append(cards[i])
    up = [len(c) - 1 for c in col]
    stock, done = cards[54:], 0

    def full(c):
        t = col[c][-13:]
        return len(t) == 13 and len(col[c]) - 13 >= up[c] and all(t[i] == (13 - i, t[0][1]) for i in range(13))

    def settle(c):
        nonlocal done
        if automatic and full(c):
            del col[c][-13:]
            done += 1
        up[c] = max(0, min(up[c], len(col[c]) - 1))

    for t in tokens:
        if t == "D":
            if not stock or not all(col):
                return "bad deal"
            for c in range(10):
                col[c].append(stock[c])
            del stock[:10]
            for c in range(10):
                settle(c)
        elif t.endswith("C"):
            c = COLMAP[int(t[:-1]) - 1]
            if automatic:
                continue
            if not full(c):
                return "bad removal"
            del col[c][-13:]
            done += 1
            settle(c)
        else:
            f, sep, k, d = re.fullmatch(r"(\d+)([:#])(\d+)>(\d+)", t).groups()
            f, d = COLMAP[int(f) - 1], COLMAP[int(d) - 1]
            start = len(col[f]) - int(k) if sep == "#" else int(k) - 1
            run = col[f][start:]
            if start < up[f] or not run or any(run[i] != (run[0][0] - i, run[0][1]) for i in range(len(run))):
                return "bad source"
            if col[d] and col[d][-1][0] != run[0][0] + 1:
                return "bad destination"
            del col[f][start:]
            col[d] += run
            settle(f)
            settle(d)
    return "won" if done == 8 or (not automatic and all(full(c) or not col[c] for c in range(10)) and not stock) else "not won"


def main(spider, path):
    decks = {}
    for line in subprocess.run([spider, "generate", "--dataset", "plspider", "--start", "0", "--count", "32001"],
                               capture_output=True, text=True, check=True).stdout.splitlines():
        i, d = line.split()
        decks[int(i)] = d
    strict, relaxed, tally = set(), set(), {}
    for line in open(path, errors="replace"):
        if not line.startswith("Won"):
            continue
        game, toks = int(line.split()[1]), line[line.index("GMT") + 3:].split()
        a, b = replay(decks[game], toks, True), replay(decks[game], toks, False)
        tally[a, b] = tally.get((a, b), 0) + 1
        if a == "won":
            strict.add(game)
        if b == "won" or a == "won":
            relaxed.add(game)
    print("lines by (automatic removal, explicit removal):", tally)
    only = sorted(relaxed - strict)
    print(f"games won: strict={len(strict)} relaxed={len(relaxed)}; relaxed only={len(only)}")
    print(" ".join(map(str, only)))


if __name__ == "__main__":
    main(*sys.argv[1:3])
