# Shuffle and confidence-bound checks (raw output of audit/shuffle.py, 2,000,000 decks)

| Test | Statistic | Degrees of freedom | p |
|---|---:|---:|---:|
| card by deck position | 5304 | 5253 | 0.309 |
| largest single deviation (z, of 5,408) | 3.81 | | 0.744 (Bonferroni) |
| vertical neighbours in the tableau | 2576 | about 2703 | 0.080 (two-sided) |
| first stock row on its landing card | 2709 | about 2703 | 0.930 (two-sided) |
| identical adjacent cards, mean 1.00132 (expected 1) | z=1.87 | | 0.061 |

largest relative difference of exact bounds from SciPy: 1.8e-08
.venv/bin/python audit/shuffle.py  15.04s user 0.62s system 117% cpu 13.343 total

Two tests were borderline (p = 0.080 and 0.061). Repeated once on 8,000,000 decks of a new stream: p = 0.702 and 0.616.
