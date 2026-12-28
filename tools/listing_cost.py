"""Estimated size of a complete listing from sampled runs of tools/firstevent (5th argument SAMPLE). python tools/listing_cost.py IDS FILES...   (FILES: ID_SAMPLE.txt with ID_SAMPLE.err)
A stage with s sampled starts of n estimated ones is scaled by n / s. Blocks of single starts are walked apart, so positions are counted once per block that meets them."""
import re
import sys

now = [l.split()[0] for l in open(sys.argv[1])]
best = {}
for f in sys.argv[2:]:
    i, k = f.split("/")[-1][:-4].split("_")
    if i not in now:
        continue
    n, walk, stages, partial = 1.0, 0.0, [], None
    for l in open(f):
        m = re.search(r"stage (\d): starts (\d+) walked (\d+) cut \d+ condemned-after-deal \d+ next (\d+)", l)
        if m:
            s, w, nx = int(m[2]), int(m[3]), int(m[4])
            walk = n * w / s
            n = n * nx / s
            stages.append((int(m[1]), walk, n))
        m = re.search(r"stage 5: starts (\d+) positions (\d+) condemned (\d+)", l)
        if m:
            partial = (5, int(m[1]), int(m[2]), int(m[3]))
    e = open(f[:-3] + "err").read().strip().split("\n")[-1]
    m = re.search(r"stage (\d) block (\d+)/(\d+) walked (\d+) biggest \d+ next (\d+)", e)
    if m and int(m[1]) > (stages[-1][0] if stages else -1):
        d = int(m[2])
        partial = (int(m[1]), d, n * int(m[4]) / d, n * int(m[5]) / d)
    m5 = re.search(r"stage 5 handled (\d+) met (\d+) condemned (\d+)", e)
    v = re.findall(rf"^{i} (.*)", open(f).read(), re.M)
    best.setdefault(i, []).append((k, stages, partial, v[:1], bool(m5) and m5[0]))
for i in now:
    for k, st, pa, v, m5 in best.get(i, []):
        print(i, k, " ".join(f"{s}:{w:.1e}>{n:.1e}" for s, w, n in st if s > 1), "| partial", pa and tuple(f"{x:.2g}" for x in pa), v, m5 or "")
