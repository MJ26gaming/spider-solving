#!/usr/bin/env python3
"""Independent audit of an spiderbm directory. usage: audit_bm.py DIR
Exit 0: complete and every check passes. Exit 3: consistent but INCOMPLETE. Exit 1: a check failed."""
import os, sys, zlib
d = sys.argv[1]
bad = []
def check(ok, what):
    if not ok: bad.append(what)

raw = open(os.path.join(d, "ledger"), "rb").read().decode()
blocks, block = [], []
for line in raw.split("\n")[:-1]:
    body, _, crc = line.rpartition(" ")
    if "%08x" % zlib.crc32(body.encode()) != crc: break
    block.append(body.split(" "))
    if block[-1][0] == "C": blocks.append(block); block = []

produced, consumed, named, processed = {}, set(), {}, {}
base, done = None, False
st = {"states": 0, "moves": 0, "deals": 0, "empty": 0, "wins": 0}
max_occ = 0.0
for n, blk in enumerate(blocks):
    check(int(blk[-1][1]) == n, "batch numbers consecutive")
    ranks_here = {int(f[1]) for f in blk if f[0] == "K"}
    check(len(ranks_here) <= 1, "one rank per batch")
    for f in blk:
        t = f[0]
        if t == "B": base = list(map(int, f[1:]))
        elif t == "P":
            check(f[1] not in produced, "segment produced once")
            produced[f[1]] = (int(f[2]), int(f[3]), int(f[4]), int(f[5], 16))
            if ranks_here: check(int(f[2]) > min(ranks_here), "successors go to later ranks")
        elif t == "N":
            key = (int(f[1]), f[2]); named.setdefault(key, []).append(n)
        elif t == "K":
            key = (int(f[1]), f[2]); space, seeds, states, moves, deals, empty, wins = map(int, f[3:10])
            check(key not in processed, "class processed once")
            check(0 < seeds <= states <= space, "class occupancy within its space")
            processed[key] = n; max_occ = max(max_occ, states / space)
            for k, v in zip(("states", "moves", "deals", "empty", "wins"), (states, moves, deals, empty, wins)): st[k] += v
        elif t == "X":
            check(f[1] in produced and f[1] not in consumed, "consumed segment was produced, once"); consumed.add(f[1])
        elif t == "D": done = True

check(base is not None, "base line present")
for key, n in processed.items():
    check(key in named, "processed class had been produced")
    if key in named: check(max(named[key]) < n, "no positions arrive after a class is processed")
for name in consumed:
    rank = produced[name][0]
    check(all(k in processed for k in named if k[0] == rank), "rank consumed only after all its classes")
pending_files = set(produced) - consumed
for name in pending_files:
    path = os.path.join(d, name)
    if not os.path.exists(path): check(False, "pending segment exists: " + name); continue
    b = open(path, "rb").read()
    check(len(b) > 4 and zlib.crc32(b[:-4]) == int.from_bytes(b[-4:], "little") == produced[name][3], "checksum of " + name)
unprocessed = [k for k in named if k not in processed]
base = base or [0] * 5
total = base[0] + st["states"]
gen = base[1] + base[2] + st["moves"] + st["deals"]
print("batches %d, classes processed %d, classes waiting %d, segments waiting %d" % (len(blocks), len(processed), len(unprocessed), len(pending_files)))
print("unique states %d (%d carried over), transitions %d, winning %d, highest class occupancy %.3f" % (total, base[0], gen, base[3] + st["wins"], max_occ))
if bad:
    for w in sorted(set(bad)): print("FAIL ", w)
    print("AUDIT FAILED"); sys.exit(1)
if done and not unprocessed and not pending_files:
    print("AUDIT PASSED: COMPLETE, winning states %d" % (base[3] + st["wins"])); sys.exit(0)
print("AUDIT: consistent, INCOMPLETE - no verdict"); sys.exit(3)
