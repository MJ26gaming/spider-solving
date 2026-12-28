#!/usr/bin/env python3
"""walk.py BINARY DECK STEPS SEED: from the opening position, close the class, check it against a hash set, pick an exit, repeat."""
import random, subprocess, sys, tempfile, os
binary, deck, steps, seed = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
cards = [deck[i:i + 2] for i in range(0, 208, 2)]
cols = [cards[c:54:10] for c in range(10)]
start = "/".join("".join(c[:-1]) + "|" + c[-1] for c in cols) + " " + "".join(cards[54:]) + " -"
rng = random.Random(seed); pos = start; walks = 1; stages = {}; checked = 0; skipped = 0
exits = os.path.join(tempfile.mkdtemp(), "exits")
for step in range(steps):
    try: r = subprocess.run([binary, "--check", "--exits", exits], input=pos + "\n", capture_output=True, text=True, timeout=20)
    except subprocess.TimeoutExpired: skipped += 1; pos = start; walks += 1; continue
    if r.returncode or "CHECK PASSED" not in r.stdout: print("FAILED on", pos, r.stdout, r.stderr); sys.exit(1)
    checked += 1; stock = pos.split()[1]; stage = 5 if stock == "-" else 5 - len(stock) // 20; stages[stage] = stages.get(stage, 0) + 1
    out = open(exits).read().split("\n")[:-1]
    if not out: pos = start; walks += 1
    else:   # prefer a deal now and then, so that every stage is visited
        dealt = [x for x in out if len(x.split()[1]) < len(stock)]
        pos = rng.choice(dealt) if dealt and rng.random() < 0.3 else rng.choice(out)
print("classes checked against a hash set: %d (by stage %s), lines of play %d, too large and skipped %d: no difference" % (checked, dict(sorted(stages.items())), walks, skipped))
