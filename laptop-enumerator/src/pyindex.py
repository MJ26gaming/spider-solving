#!/usr/bin/env python3
"""A second implementation of the class numbering, written from INDEXING.md and sharing no code with codec.h.
  pyindex.py small  DECK SPIDERBM DIR          exhaustive check of small classes, compared with the C++ 'dump'
  pyindex.py sample DECK DIR ORIGINALDIR N     decode N set bits per class of a converted checkpoint; each must be a pending record"""
import itertools, os, random, subprocess, sys, functools
RANKS, SUITS = "A23456789TJQK", "CDHS"
mode, deck = sys.argv[1], sys.argv[2]
cards = [1 + SUITS.index(deck[i + 1]) * 13 + RANKS.index(deck[i]) for i in range(0, 208, 2)]
orig = [[] for _ in range(10)]
for i in range(54): orig[i % 10].append(cards[i])
rk = lambda c: (c - 1) % 13
su = lambda c: (c - 1) // 13

def rec_len(b, at):
    k = int.from_bytes(b[at:at + 6], "little")
    rem = [(k >> (2 * (3 - i))) & 3 for i in range(4)]; k >>= 8
    down = [(k >> (3 * (9 - i))) & 7 for i in range(10)]; stage = k >> 30
    return 6 + (6 * (54 + 10 * stage - sum(down) - 13 * sum(rem) + 10) + 7) // 8

def decode(b):
    key = int.from_bytes(b[:6], "little"); k = key >> 8
    down = [(k >> (3 * (9 - i))) & 7 for i in range(10)]; stage = k >> 30
    bits, cols = int.from_bytes(b[6:], "little"), []
    for i in range(10):
        col = orig[i][:down[i]]
        while True:
            v = bits & 63; bits >>= 6
            if not v: break
            col.append(v)
        cols.append(col)
    return key, stage, down, cols

def encode(key, stage, down, cols):
    order = list(range(10))
    if stage == 5:
        free = [i for i in range(10) if not down[i]]
        for slot, src in zip(free, sorted(free, key=lambda i: cols[i])): order[slot] = src
    bits, n = 0, 0
    for i in order:
        for c in cols[i][down[i]:] + [0]:
            bits |= c << n; n += 6
    return key.to_bytes(6, "little") + bits.to_bytes((n + 7) // 8, "little")

def frozen_top(down, col):
    for j in range(len(col) - 1, down, -1):
        if rk(col[j - 1]) != rk(col[j]) + 1: return j + 1
    return down + 1 if down else 0

class Class:
    def __init__(self, rec):
        self.key, self.stage, self.down, cols = decode(rec)
        fixed, loose, movable = [], [], []
        for i in range(10):
            top = frozen_top(self.down[i], cols[i])
            frozen = tuple(cols[i][self.down[i]:top])
            movable += cols[i][top:]
            is_loose = self.stage == 5 and not self.down[i]
            (loose if is_loose else fixed).append(dict(col=i, frozen=frozen, anchor=rk(cols[i][top - 1]) if top else None, loose=is_loose, tied=False))
        loose.sort(key=lambda s: s["frozen"])
        for a, b in zip(loose, loose[1:]): b["tied"] = a["frozen"] == b["frozen"]
        self.slots = fixed + loose
        self.total = tuple(sum(rk(c) == r for c in movable) for r in range(13))
        self.orders = [sorted(set(itertools.permutations(sorted(su(c) for c in movable if rk(c) == r)))) for r in range(13)]
        # suit orders are numbered by the permutation order of the suit list, first holder most significant
        self.suit_space = 1
        for o in self.orders: self.suit_space *= len(o)
        self.count = functools.lru_cache(maxsize=None)(self._count)
        self.layouts = self.count(0, 0, self.total)
        self.space = self.layouts * self.suit_space

    def choices(self, slot):
        if slot["anchor"] is not None:
            return [tuple(range(slot["anchor"] - 1, slot["anchor"] - 1 - k, -1)) for k in range(slot["anchor"] + 1)]
        return [()] + [tuple(range(s, s - n, -1)) for s in range(13) for n in range(1, s + 2)]

    def _count(self, c, prev, rem):
        if c == len(self.slots): return 1 if not any(rem) else 0
        s = self.slots[c]
        opts = self.choices(s)
        total = 0
        for ch in range(prev if s["tied"] else 0, len(opts)):
            after = self.take(rem, opts[ch])
            if after is not None: total += self.count(c + 1, self.tie(c + 1, ch), after)
        return total

    def tie(self, c, ch):
        return ch if c < len(self.slots) and self.slots[c]["tied"] else 0

    def take(self, rem, ranks):
        r = list(rem)
        for x in ranks:
            if not r[x]: return None
            r[x] -= 1
        return tuple(r)

    def unrank(self, index):
        layout, sidx = divmod(index, self.suit_space)
        order = []
        for o in self.orders:
            order.append(o[sidx % len(o)]); sidx //= len(o)
        cols = [None] * 10
        loose_cols = iter(i for i in range(10) if self.stage == 5 and not self.down[i])
        rem, prev, used = self.total, 0, [0] * 13
        for c, s in enumerate(self.slots):
            for ch in range(prev if s["tied"] else 0, len(self.choices(s))):
                ranks = self.choices(s)[ch]
                after = self.take(rem, ranks)
                n = 0 if after is None else self.count(c + 1, self.tie(c + 1, ch), after)
                if layout < n: break
                layout -= n
            at = next(loose_cols) if s["loose"] else s["col"]
            col = orig[at][:self.down[at]] + list(s["frozen"])
            for x in ranks:
                col.append(1 + order[x][used[x]] * 13 + x); used[x] += 1
            cols[at] = col
            rem, prev = after, ch
        return encode(self.key, self.stage, self.down, cols)

def segments(d):
    for name in sorted(os.listdir(d)):
        if not name.startswith("s_") or name.endswith(".tmp"): continue
        b = open(os.path.join(d, name), "rb").read()
        assert b[:5] == b"SPBM1"
        rank, ncls = int.from_bytes(b[5:9], "little"), int.from_bytes(b[9:13], "little"); at = 13
        for _ in range(ncls):
            n = int.from_bytes(b[at:at + 4], "little"); at += 4
            rec = b[at:at + n]; at += n
            space, positions, pages = (int.from_bytes(b[at + 8 * i:at + 8 * i + 8], "little") for i in range(3)); at += 24
            index, frames = [], []
            for _ in range(pages):
                index.append(int.from_bytes(b[at:at + 8], "little")); z = int.from_bytes(b[at + 8:at + 12], "little"); at += 12
                frames.append(b[at:at + z]); at += z
            yield rank, rec, space, positions, index, frames

def set_bits(index, frames):
    data = subprocess.run(["zstd", "-dqc"], input=b"".join(frames), stdout=subprocess.PIPE, check=True).stdout
    assert len(data) == 4096 * len(index)
    out = []
    for k, p in enumerate(index):
        v = int.from_bytes(data[4096 * k:4096 * (k + 1)], "little")
        while v:
            low = v & -v; out.append(p * 32768 + low.bit_length() - 1); v ^= low
    return out

random.seed(1)
if mode == "small":
    binary, d = sys.argv[3], sys.argv[4]
    done = indices = 0
    for rank, rec, space, positions, index, frames in segments(d):
        if not 50 < space <= 4000: continue
        c = Class(rec)
        assert c.space == space, ("space", c.space, space)
        mine = [c.unrank(i) for i in range(space)]
        out = subprocess.run([binary, "dump", deck, rec.hex()], input="\n".join(map(str, range(space))).encode(), stdout=subprocess.PIPE, check=True).stdout.decode().split("\n")
        canon = {}
        for i, line in enumerate(out[1:space + 1]):
            _, back, hexrec = line.split()
            assert bytes.fromhex(hexrec) == mine[i], ("unrank differs", i)
            canon.setdefault(mine[i], set()).add(int(back))
        # each position has one canonical index, and that index gives the position back
        for pos, ranks in canon.items():
            assert len(ranks) == 1 and mine[next(iter(ranks))] == pos, "rank is not an inverse"
        # every bit the checkpoint holds is canonical
        for i in set_bits(index, frames):
            assert int(out[1 + i].split()[1]) == i, "stored bit is not canonical"
        done += 1; indices += space
        if done == 60: break
    print("small classes: %d, indices %d: Python and C++ unrank agree; rank is its inverse on canonical indices" % (done, indices))
else:
    d, old, per = sys.argv[3], sys.argv[4], int(sys.argv[5])
    want = {}   # rank -> list of (class, record)
    total = 0
    for rank, rec, space, positions, index, frames in segments(d):
        c = Class(rec)
        assert c.space == space
        bits = set_bits(index, frames)
        assert len(bits) == positions
        for i in random.sample(bits, min(per, len(bits))):
            want.setdefault(rank, set()).add(c.unrank(i)); total += 1
    found = 0
    for rank, records in want.items():
        left = set(records)
        lengths = {len(r) for r in records}
        for name in os.listdir(old):
            if not left or not name.startswith("r%d_" % rank): continue
            b = open(os.path.join(old, name), "rb").read()
            at = 0
            while at + 6 <= len(b) and left:
                n = rec_len(b, at); left.discard(b[at:at + n]); at += n
        assert not left, ("decoded position not among the pending records", rank, len(left))
        found += len(records)
    print("sample: %d decoded positions, all present among the original pending records" % found)
