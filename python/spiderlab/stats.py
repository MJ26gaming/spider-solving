"""Exact binomial bounds and quantiles, standard library only."""
import math


def betainc(a, b, x):
    """Regularised incomplete beta function (Lentz continued fraction)."""
    if x <= 0:
        return 0.0
    if x >= 1:
        return 1.0
    if x > (a + 1) / (a + b + 2):
        return 1 - betainc(b, a, 1 - x)
    front = math.exp(math.lgamma(a + b) - math.lgamma(a) - math.lgamma(b) + a * math.log(x) + b * math.log1p(-x)) / a
    c, d = 1.0, 1 - (a + b) * x / (a + 1)
    d = 1 / (d if abs(d) > 1e-300 else 1e-300)
    f = d
    for m in range(1, 100000):
        for num in (m * (b - m) * x / ((a + 2 * m - 1) * (a + 2 * m)),
                    -(a + m) * (a + b + m) * x / ((a + 2 * m) * (a + 2 * m + 1))):
            d = 1 + num * d
            d = 1 / (d if abs(d) > 1e-300 else 1e-300)
            c = 1 + num / c
            c = c if abs(c) > 1e-300 else 1e-300
            f *= c * d
        if abs(c * d - 1) < 1e-15:
            break
    return front * f


def _quantile(a, b, p):
    lo, hi = 0.0, 1.0
    for _ in range(200):
        mid = (lo + hi) / 2
        if betainc(a, b, mid) < p:
            lo = mid
        else:
            hi = mid
    return (lo + hi) / 2


def lower_bound(k, n, conf=0.95):
    """Exact one-sided Clopper-Pearson lower bound for k successes in n."""
    return 0.0 if k == 0 else _quantile(k, n - k + 1, 1 - conf)


def upper_bound(k, n, conf=0.95):
    return 1.0 if k == n else _quantile(k + 1, n - k, conf)


def quantile(values, p, censored=0):
    """p-quantile over solved values plus `censored` items known only to be larger. None if undetermined."""
    v = sorted(values)
    i = max(0, math.ceil(p * (len(v) + censored)) - 1)
    return v[i] if i < len(v) else None
