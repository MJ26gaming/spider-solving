"""Table from tools/beamfin output. python -m spiderlab.h5beam FILE..."""
import sys

print("| Beam width | Deals | Won by the beam alone | Finisher succeeds | Finisher only | Beam only | Positions expanded until solved, beam | with finisher | Reduction, paired deals | Finisher time per call | Finisher share of time |\n|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
for f in sys.argv[1:]:
    r = [list(map(int, l.split()[1:])) for l in open(f)]
    n, w, z = len(r), [x for x in r if x[0]], [x for x in r if x[2]]
    both = [x for x in r if x[0] and x[2]]
    a, b = sum(x[1] for x in both), sum(x[3] for x in both)
    fin, sea = sum(x[5] for x in both), sum(x[7] for x in both)
    print(f"| {f.split('beam')[-1][:-4]} | {n:,} | {len(w) / n:.1%} | {len(z) / n:.1%} | {len(z) - len(both)} | {len(w) - len(both)} | {a / len(both):,.0f} | {b / len(both):,.0f} | {1 - b / a:.1%} | {1000 * sum(x[5] for x in r) / max(1, sum(x[4] for x in r)):,.0f} ns | {fin / (fin + sea):.2%} |")
