"""Deals of a stream of sha256ctr-fy-v1: python tools/make_deals.py STREAM FROM COUNT PROCS > "index deck" lines. Same generator as `spider generate` (checked in the first line of output to stderr)."""
import hashlib
import multiprocessing
import subprocess
import sys


def deck(a):
    ds, i = a
    p, blk, buf = f"spider-research/sha256ctr-fy-v1/{ds}/{i}/", 0, b""
    c = ["A23456789TJQK"[k % 13] + "CDHS"[k // 13 % 4] for k in range(104)]
    for k in range(103, 0, -1):
        n = k + 1
        rem = 2**64 % n
        while True:
            if not buf:
                buf = hashlib.sha256((p + str(blk)).encode()).digest()
                blk += 1
            x = int.from_bytes(buf[:8], "big")
            buf = buf[8:]
            if x < 2**64 - rem:
                break
        j = x % n
        c[k], c[j] = c[j], c[k]
    return "".join(c)


if __name__ == "__main__":
    ds, a, n, procs = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
    ref = subprocess.run(["build/spider", "generate", "--dataset", ds, "--start", str(a + n - 1)], capture_output=True, text=True).stdout.split()[1]
    assert ref == deck((ds, a + n - 1)), "generators differ"
    with multiprocessing.Pool(procs) as p:
        for i, d in enumerate(p.imap(deck, ((ds, a + k) for k in range(n)), 500)):
            print(a + i, d)
