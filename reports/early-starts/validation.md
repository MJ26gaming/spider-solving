# Validation of the choice of starts on fresh deals

Written by `tools/validate_starts.py`; protocol: `protocol_validation.md`.

300 hard deals; one replayed win per deal and arm, 0 failures. A beam of width 128,000 wins 228.

| Arm | deals won | of those the wide beam misses | starts that win | GPU seconds | deals won at the GPU time of R |
|---|---:|---:|---:|---:|---:|
| R: random | 275 | 54 of 72 | 16.9% | 1495 | 275.0 |
| B: best-rated | 258 | 52 of 72 | 22.0% | 1542 | 257.5 |
| D: evaluation + distance | 277 | 55 of 72 | 19.8% | 1541 | 276.1 |
| V: distance only | 276 | 54 of 72 | 16.8% | 1485 | 275.7 |
| T: random in the best tenth | 276 | 56 of 72 | 19.6% | 1526 | 275.6 |
| N: neighbours of one random start | 238 | 42 of 72 | 17.1% | 1448 | 237.4 |

**Primary: D against R.** Only D 8, only R 6; exact McNemar p = 0.791; difference +2 deals, 95% bootstrap -5 to +9.

| Secondary | only first | only second | p | p, Holm |
|---|---:|---:|---:|---:|
| B against R | 5 | 22 | 0.00151 | 0.00303 |
| T against B | 19 | 1 | 4.01e-05 | 0.00012 |
| N against R | 1 | 38 | 1.46e-10 | 5.82e-10 |
| V against D | 3 | 4 | 1 | 1 |

**Mixtures** of the b best-rated and 200 - b random starts, expected deals won:

| b | deals | difference to R, 95% bootstrap |
|---:|---:|---:|
| 12 | 275.4 | +0.4 (-0.9 to +2.7) |
| 20 | 275.0 | +0.0 (-1.4 to +2.4) |
