# Mixtures of best-rated and random starts

Written by `tools/mixture.py` from stored outcomes. **Exploratory.**

**73 fresh hard deals**

| best-rated starts b | formula, b of the 200 best | b best exactly | the same at equal GPU time | difference to random only, 95% interval | GPU seconds |
|---:|---:|---:|---:|---:|---:|
| 0 | 66.0 | 66.0 | 66.0 | +0.0 (+0.0 to +0.0) | 370 |
| 5 | 65.9 | 65.8 | 65.7 | -0.3 (-0.5 to -0.1) | 371 |
| 10 | 65.8 | 65.7 | 65.5 | -0.5 (-1.0 to -0.2) | 371 |
| 20 | 65.6 | 65.3 | 65.1 | -0.9 (-1.7 to -0.3) | 372 |
| 30 | 65.5 | 65.1 | 64.9 | -1.1 (-2.2 to -0.3) | 372 |
| 40 | 65.3 | 64.0 | 63.7 | -2.3 (-4.8 to -0.5) | 373 |
| 60 | 65.1 | 64.7 | 64.5 | -1.5 (-4.6 to +1.6) | 375 |
| 80 | 65.0 | 64.2 | 64.0 | -2.0 (-5.4 to +1.2) | 377 |
| 100 | 64.8 | 63.7 | 63.3 | -2.7 (-6.3 to +0.7) | 378 |
| 120 | 64.5 | 63.6 | 63.2 | -2.8 (-6.6 to +0.7) | 380 |
| 140 | 64.1 | 62.9 | 62.3 | -3.7 (-7.8 to +0.1) | 382 |
| 160 | 63.5 | 62.2 | 61.9 | -4.1 (-8.6 to -0.0) | 384 |
| 180 | 62.8 | 63.0 | 62.7 | -3.3 (-7.7 to +0.8) | 386 |
| 190 | 62.3 | 62.4 | 62.3 | -3.7 (-8.4 to +0.5) | 387 |
| 200 | 61.0 | 61.0 | 62.1 | -3.9 (-8.8 to +0.2) | 388 |

formula: largest at b = 0: 66.0 deals against 66.0 random only and 61.0 best only. In resamples the optimum lies at 0 to 143; judged on the deals left out, the gain is -0.6 (95%: -5.3 to +0.0).

exact, equal GPU time: largest at b = 0: 66.0 deals against 66.0 random only and 62.1 best only. In resamples the optimum lies at 0 to 110; judged on the deals left out, the gain is -0.9 (95%: -6.2 to +0.0).

**42 resistant primary deals**

| best-rated starts b | formula, b of the 200 best | b best exactly | the same at equal GPU time | difference to random only, 95% interval | GPU seconds |
|---:|---:|---:|---:|---:|---:|
| 0 | 20.0 | 20.0 | 20.0 | +0.0 (+0.0 to +0.0) | 111 |
| 5 | 20.1 | 19.8 | 19.8 | -0.2 (-0.4 to -0.1) | 111 |
| 10 | 20.1 | 19.6 | 19.6 | -0.4 (-0.7 to -0.2) | 112 |
| 20 | 20.2 | 20.2 | 20.1 | +0.1 (-1.3 to +2.4) | 112 |
| 30 | 20.1 | 19.7 | 19.6 | -0.4 (-2.0 to +2.1) | 113 |
| 40 | 20.0 | 19.5 | 19.3 | -0.7 (-2.5 to +1.9) | 113 |
| 60 | 19.6 | 18.6 | 18.6 | -1.4 (-3.7 to +1.3) | 114 |
| 80 | 19.1 | 17.7 | 17.7 | -2.3 (-4.9 to +0.8) | 115 |
| 100 | 18.5 | 17.0 | 17.0 | -3.0 (-6.0 to +0.3) | 115 |
| 120 | 18.0 | 16.4 | 16.6 | -3.4 (-6.9 to +0.1) | 115 |
| 140 | 17.5 | 16.2 | 16.5 | -3.5 (-7.3 to +0.2) | 116 |
| 160 | 16.8 | 15.2 | 15.8 | -4.2 (-8.4 to -0.1) | 116 |
| 180 | 16.1 | 14.9 | 16.2 | -3.8 (-8.8 to +1.0) | 116 |
| 190 | 15.6 | 14.1 | 15.9 | -4.1 (-9.2 to +0.8) | 117 |
| 200 | 15.0 | 15.0 | 16.7 | -3.3 (-9.0 to +2.3) | 118 |

formula: largest at b = 17: 20.2 deals against 20.0 random only and 15.0 best only. In resamples the optimum lies at 0 to 120; judged on the deals left out, the gain is -0.8 (95%: -5.5 to +0.4).

exact, equal GPU time: largest at b = 12: 20.5 deals against 20.0 random only and 16.7 best only. In resamples the optimum lies at 0 to 198; judged on the deals left out, the gain is -0.9 (95%: -9.2 to +0.0).

**all 115**

| best-rated starts b | formula, b of the 200 best | b best exactly | the same at equal GPU time | difference to random only, 95% interval | GPU seconds |
|---:|---:|---:|---:|---:|---:|
| 0 | 86.0 | 86.0 | 86.0 | +0.0 (+0.0 to +0.0) | 481 |
| 5 | 86.0 | 85.6 | 85.5 | -0.5 (-0.8 to -0.3) | 482 |
| 10 | 85.9 | 85.2 | 85.0 | -1.0 (-1.5 to -0.5) | 483 |
| 20 | 85.8 | 85.5 | 85.2 | -0.8 (-2.5 to +1.7) | 484 |
| 30 | 85.6 | 84.8 | 84.5 | -1.5 (-3.5 to +1.1) | 485 |
| 40 | 85.3 | 83.4 | 83.0 | -3.0 (-6.2 to +0.2) | 487 |
| 60 | 84.7 | 83.4 | 83.1 | -2.9 (-6.8 to +1.2) | 489 |
| 80 | 84.0 | 82.0 | 81.7 | -4.3 (-8.6 to +0.1) | 491 |
| 100 | 83.3 | 80.7 | 80.3 | -5.7 (-10.3 to -0.8) | 493 |
| 120 | 82.5 | 80.0 | 79.8 | -6.2 (-11.2 to -1.1) | 495 |
| 140 | 81.5 | 79.0 | 78.8 | -7.2 (-12.8 to -1.6) | 498 |
| 160 | 80.4 | 77.4 | 77.7 | -8.3 (-14.4 to -2.2) | 500 |
| 180 | 78.9 | 77.9 | 79.0 | -7.0 (-13.7 to -0.6) | 502 |
| 190 | 78.0 | 76.5 | 78.3 | -7.7 (-14.7 to -1.1) | 504 |
| 200 | 76.0 | 76.0 | 78.8 | -7.2 (-14.7 to +0.2) | 505 |

formula: largest at b = 0: 86.0 deals against 86.0 random only and 76.0 best only. In resamples the optimum lies at 0 to 77; judged on the deals left out, the gain is -0.8 (95%: -5.5 to +0.0).

exact, equal GPU time: largest at b = 0: 86.0 deals against 86.0 random only and 78.8 best only. In resamples the optimum lies at 0 to 52; judged on the deals left out, the gain is -1.0 (95%: -7.6 to +0.0).
