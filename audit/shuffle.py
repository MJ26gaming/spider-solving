"""Uniformity of the generator: chi-square tests on 2,000,000 decks of a dedicated 'audit' stream (SciPy, NumPy).
Also cross-checks the exact confidence bounds against SciPy."""
import pathlib
import subprocess
import sys

import numpy as np
from scipy import stats as st

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "python"))
from spiderlab import stats, verify  # noqa: E402

N, CH = 2_000_000, 100_000
lut = np.zeros(65536, np.uint8)
for r, a in enumerate("A23456789TJQK"):
    for s, b in enumerate("CDHS"):
        lut[ord(a) | ord(b) << 8] = 13 * s + r
pos = np.zeros((104, 52), np.int64)
pair = np.zeros((52, 52), np.int64)   # neighbours in one column: deck positions i and i+10
stockpair = np.zeros((52, 52), np.int64)  # stock card and the top card it lands on
same = np.zeros(N, np.int16)
for k in range(0, N, CH):
    raw = subprocess.run([str(ROOT / "build/spider"), "generate", "--dataset", "audit", "--start", str(k), "--count", str(CH)], capture_output=True, check=True).stdout
    d = np.frombuffer(b"".join(l[-208:] for l in raw.splitlines()), dtype="<u2").reshape(CH, 104)
    c = lut[d].astype(np.int64)
    pos += np.bincount((np.arange(104) * 52 + c).ravel(), minlength=104 * 52).reshape(104, 52)
    for i in range(0, 44):
        pair += np.bincount(c[:, i] * 52 + c[:, i + 10], minlength=2704).reshape(52, 52)
    for i in range(10):
        stockpair += np.bincount(c[:, 44 + i] * 52 + c[:, 54 + (44 + i) % 10], minlength=2704).reshape(52, 52)
    same[k:k + CH] = (c[:, :-1] == c[:, 1:]).sum(1)

print("| Test | Statistic | Degrees of freedom | p |\n|---|---:|---:|---:|")
# Each deck contributes a permutation, so row sums and column sums are both fixed. Under H0 the statistic
# sum (o-e)^2/e, scaled by 103/104 per the permutation covariance, is chi-square with 103*51 dof.
e = N / 52
x = ((pos - e) ** 2 / e).sum() * 103 / 104
print(f"| card by deck position | {x:.0f} | {103 * 51} | {st.chi2.sf(x, 103 * 51):.3f} |")
z = (pos - e) / np.sqrt(e * (1 - 1 / 52))
print(f"| largest single deviation (z, of 5,408) | {abs(z).max():.2f} | | {min(1, 5408 * 2 * st.norm.sf(abs(z).max())):.3f} (Bonferroni) |")
ex = np.full((52, 52), 4 / (104 * 103))
np.fill_diagonal(ex, 2 / (104 * 103))
for name, m, k in (("vertical neighbours in the tableau", pair, 44), ("first stock row on its landing card", stockpair, 10)):
    e = ex * N * k
    x = ((m - e) ** 2 / e).sum()
    print(f"| {name} | {x:.0f} | about 2703 | {2 * min(st.chi2.sf(x, 2703), st.chi2.cdf(x, 2703)):.3f} (two-sided) |")
mean = 103 * 1 / 103  # expected identical adjacent pairs: 103 * (1/103)
t = (same.mean() - mean) / (same.std() / np.sqrt(N))
print(f"| identical adjacent cards, mean {same.mean():.5f} (expected 1) | z={t:.2f} | | {2 * st.norm.sf(abs(t)):.3f} |")

worst = 0
for n in (10, 1000, 10_000, 1_000_000, 30_000_000):
    for k in {0, 1, n // 2, n - 3000 if n > 3000 else 5, n - 100 if n > 100 else 3, n - 1, n}:
        for conf in (.95, .975, .99, .995):
            a = 0.0 if k == 0 else st.beta.ppf(1 - conf, k, n - k + 1)
            b = 1.0 if k == n else st.beta.ppf(conf, k + 1, n - k)
            worst = max(worst, abs(stats.lower_bound(k, n, conf) - a) / max(1 - a, 1e-300) if k else 0, abs(stats.upper_bound(k, n, conf) - b) / b)
print(f"\nlargest relative difference of exact bounds from SciPy: {worst:.1e}")
