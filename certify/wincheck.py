#!/usr/bin/env python3
"""wincheck: checks winning lines of four-suit Spider. Python 3 standard library only, one file, shares no code with any solver.

    python3 wincheck.py FILE      lines "<deck of 208 characters><tab or comma><moves>"; use - for standard input
Exit 0 if every line wins. Rules (spider4-strict-v1): deck cards 0-53 go to columns i % 10, the last of each column face up; stock rows of ten follow and need ten occupied columns.
A move "ftn" takes the last n (hexadecimal) face-up cards of column f, one suit in descending order, to column t: onto a card one rank higher, or onto an empty column. "D" deals a row.
A complete suited run K..A at the end of a column leaves at once, then the last card is turned up. Won when eight runs have left."""
import sys

RANK = "A23456789TJQK"


def check(deck, moves):
    if len(deck) != 208:
        return "deck must have 208 characters"
    card = [(RANK.find(deck[i]) + 1, deck[i + 1]) for i in range(0, 208, 2)]
    if sorted(card) != sorted([(r, s) for r in range(1, 14) for s in "CDHS"] * 2):
        return "not two decks"
    col = [card[c:54:10] for c in range(10)]          # bottom first
    down = [len(x) - 1 for x in col]                    # face-down cards
    stock = [card[i:i + 10] for i in range(54, 104, 10)]
    runs = 0
    for n, m in enumerate(moves.split(), 1):
        if m == "D":
            if not stock or not all(col):
                return f"move {n}: no row can be dealt"
            for x, k in zip(col, stock.pop(0)):
                x.append(k)
            touched = range(10)
        else:
            if len(m) != 3 or m[0] not in "0123456789" or m[1] not in "0123456789" or m[2] not in "123456789abcd":
                return f"move {n}: unreadable"
            f, t, q = int(m[0]), int(m[1]), int(m[2], 16)
            if f == t or q > len(col[f]) - down[f]:
                return f"move {n}: not that many face-up cards"
            unit = col[f][-q:]
            if any(b != (a[0] - 1, a[1]) for a, b in zip(unit, unit[1:])):
                return f"move {n}: not one suited run"
            if col[t] and col[t][-1][0] != unit[0][0] + 1:
                return f"move {n}: does not fit"
            del col[f][-q:]
            col[t].extend(unit)
            touched = (f, t)
        for c in touched:
            x = col[c]
            if len(x) - down[c] >= 13 and all(x[-1 - i] == (i + 1, x[-1][1]) for i in range(13)):
                del x[-13:]
                runs += 1
            if x and len(x) == down[c]:
                down[c] -= 1
    return None if runs == 8 else f"only {runs} runs"


if __name__ == "__main__":
    good = bad = 0
    for line in sys.stdin if sys.argv[1] == "-" else open(sys.argv[1]):
        line = line.rstrip("\n")
        if line:
            problem = check(line[:208], line[209:])
            good, bad = good + (problem is None), bad + (problem is not None)
            if problem:
                print(f"line {good + bad}: {problem}")
    print(f"{good} lines win, {bad} rejected")
    sys.exit(bool(bad))
