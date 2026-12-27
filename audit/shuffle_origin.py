"""Is plspider's shuffle prone to structural losses? Inputs: outputs of scan2 (see reports/shuffle)."""
import collections
import sys

import numpy as np
from scipy import stats as st

d = sys.argv[1]
ids = lambda f: [int(l.split()[1]) for l in open(f"{d}/{f}")]
M = 100_000_000
rows = [("uniform (SHA-256), 100M", 80 + len(ids("ex2.txt")), M), ("uniform (xoshiro256**), 100M", len(ids("xo.txt")), M),
        ("uniform (SHA-256, stream 'r'), 100M", len(ids("dsr.txt")), M), ("plspider seeds 1 to 100M", len(ids("lcg_1.txt")), M), ("plspider seeds from 2,000,000,000", len(ids("lcg_2000000000.txt")), M),
        ("plspider seeds at random, 100M", len(ids("lcgr.txt")), M)]
print("| Deals | Structural losses | Per million | 95% interval |\n|---|---:|---:|---|")
for n, k, m in rows:
    print(f"| {n} | {k} | {k / m * 1e6:.2f} | {st.chi2.ppf(.025, 2 * k) / 2 / m * 1e6:.2f} to {st.chi2.ppf(.975, 2 * k + 2) / 2 / m * 1e6:.2f} |")
k = np.array([r[1] for r in rows])
print(f"\nAll six equal: chi-square p = {st.chisquare(k).pvalue:.3f}")
u, l = k[:3].sum(), k[3:].sum()
ci = st.binomtest(int(l), int(u + l), 0.5).proportion_ci()
print(f"plspider / uniform rate ratio {l / u:.3f} (95% {ci.low / (1 - ci.low) * 1:.3f} to {ci.high / (1 - ci.high) * 1:.3f}), p = {st.binomtest(int(l), int(u + l), .5).pvalue:.3f}")
c = collections.Counter(i // 32000 for i in ids("lcg_1.txt")) + collections.Counter((i - 2_000_000_000) // 32000 + 10**6 for i in ids("lcg_2000000000.txt"))
W, lam = 2 * M // 32000, (k[3] + k[4]) / (2 * M) * 32000
obs = [W - len(c)] + [sum(v == j for v in c.values()) for j in (1, 2)] + [sum(v > 2 for v in c.values())]
ex = [W * st.poisson.pmf(j, lam) for j in (0, 1, 2)] + [W * st.poisson.sf(2, lam)]
print(f"\nWindows of 32,000 consecutive seeds holding 0 / 1 / 2 / more losses: observed {obs}, Poisson {[round(float(x), 1) for x in ex]}")
for name, rate in (("uniform", u / (3 * M)), ("plspider family", l / (3 * M))):
    print(f"P(2 or more in 32,000) at the {name} rate: {st.poisson.sf(1, rate * 32000):.4f}")
for hi in (32_000, 1_000_000, 10_000_000):
    n = sum(1 <= i <= hi for i in ids("lcg_1.txt"))
    print(f"seeds 1 to {hi:,}: {n} losses, expected {hi * u / (3 * M):.2f}, P(this many or more) {st.poisson.sf(n - 1, hi * u / (3 * M)):.3f}")
a = np.bincount([(i - 1) // 10**6 for i in ids("lcg_1.txt")], minlength=100)
print(f"\nBlocks of 1M consecutive seeds, seeds 1 to 100M: dispersion chi-square p = {st.chi2.sf(((a - a.mean()) ** 2 / a.mean()).sum(), 99):.3f}; largest counts {[int(x) for x in sorted(a)[-3:][::-1]]}")
