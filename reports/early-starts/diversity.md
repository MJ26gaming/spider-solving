# Similarity of the starts and quality of the evaluation

Written by `tools/diversity.py` from stored outcomes. **Exploratory.**

**fresh, 73 deals**, mean over deals

| Measure | best-rated | random | worst-rated |
|---|---:|---:|---:|
| starts | 200.00 | 200.00 | 200.00 |
| different positions | 200.00 | 200.00 | 200.00 |
| different first moves | 1.86 | 2.99 | 2.38 |
| different first five moves | 6.49 | 25.51 | 13.59 |
| moves shared by two starts at the beginning | 14.53 | 8.67 | 11.46 |
| cards in the same place, two starts | 0.79 | 0.72 | 0.80 |
| the same, start and its nearest neighbour | 0.97 | 0.89 | 0.97 |
| same exposed card before the row, share of columns | 0.46 | 0.32 | 0.47 |
| different sets of exposed cards before the row | 150.00 | 178.37 | 148.27 |

**resistant, 42 deals**, mean over deals

| Measure | best-rated | random | worst-rated |
|---|---:|---:|---:|
| starts | 199.71 | 199.71 | 199.71 |
| different positions | 199.71 | 199.71 | 199.71 |
| different first moves | 2.07 | 3.64 | 2.81 |
| different first five moves | 12.17 | 44.60 | 22.50 |
| moves shared by two starts at the beginning | 7.67 | 3.43 | 4.42 |
| cards in the same place, two starts | 0.80 | 0.73 | 0.80 |
| the same, start and its nearest neighbour | 0.97 | 0.89 | 0.97 |
| same exposed card before the row, share of columns | 0.54 | 0.40 | 0.53 |
| different sets of exposed cards before the row | 114.64 | 165.55 | 115.93 |

**Do similar starts share their fate?** Pairs of the same deal, only deals with wins and losses in the pool. Ratio of pairs that both win to what independent outcomes with the deal's own rate would give (1 = no relation).

| Cards in the same place | best | random | worst |
|---|---:|---:|---:|
| 0-10% | - | - | - |
| 10-20% | - | - | - |
| 20-30% | - | - | - |
| 30-40% | - | - | - |
| 40-50% | 1.49 (4,049) | 0.67 (3,871) | 0.00 (624) |
| 50-60% | 0.86 (62,284) | 0.95 (109,603) | 0.91 (37,914) |
| 60-70% | 0.90 (162,418) | 0.91 (527,074) | 0.96 (154,449) |
| 70-80% | 0.98 (520,795) | 1.02 (829,697) | 0.95 (360,626) |
| 80-90% | 1.02 (600,884) | 1.15 (233,043) | 0.98 (511,594) |
| 90-100% | 1.13 (161,970) | 1.28 (8,112) | 1.22 (168,593) |

**Evaluation without crowding.** From the random pool alone: its k best, k random (expected) and k worst starts, against the k best of *all* positions.

| k | deals won: k best of all positions | k best of the random pool | k random | k worst of the random pool |
|---:|---:|---:|---:|---:|
| 10 | 45 | 54 | 48.5 | 46 |
<!-- 10: pool best - random +5.5 (+0.3 to +10.9); extreme best - pool best -9.0 (-16.0 to -2.0); extreme best - random -3.5 (-9.9 to +2.8) -->
| 20 | 52 | 62 | 58.3 | 53 |
<!-- 20: pool best - random +3.7 (-1.7 to +9.5); extreme best - pool best -10.0 (-17.0 to -3.0); extreme best - random -6.3 (-12.5 to -0.3) -->
| 40 | 59 | 68 | 66.7 | 64 |
<!-- 40: pool best - random +1.3 (-4.2 to +6.9); extreme best - pool best -9.0 (-17.0 to -2.0); extreme best - random -7.7 (-13.8 to -1.7) -->
| 60 | 63 | 73 | 71.1 | 66 |
<!-- 60: pool best - random +1.9 (-3.7 to +7.5); extreme best - pool best -10.0 (-19.0 to -2.0); extreme best - random -8.1 (-15.3 to -1.2) -->
| 100 | 66 | 76 | 76.9 | 74 |
<!-- 100: pool best - random -0.9 (-5.9 to +3.9); extreme best - pool best -10.0 (-19.0 to -1.0); extreme best - random -10.9 (-18.3 to -3.9) -->

**Winning starts by rank** (random pool, all deals): 15%, 14%, 14%, 14%, 14%, 13%, 13%, 14%, 11%, 12% from the best to the worst tenth. The 200 best of all positions: 18%.

**The evaluation deal by deal** (random pool; probability that a winning start is rated above a losing one; 0.5 = useless). 86 deals with both outcomes: mean 0.55, quartiles 0.46 / 0.54 / 0.64. Significantly helpful (p < 0.025) in 15 deals, significantly misleading in 1; by chance about 2 each.

**The 14 deals that random starts won and the best-rated missed**

| Deal | positions | random wins of 200 | AUC in the random pool | best rank of a winning random start (share of all positions) | chance of no win in 200 independent starts at the random rate |
|---|---:|---:|---:|---:|---:|
| f19833 | 199,999 | 1 | 0.18 | 86.0% | 0.367 |
| f20610 | 184,584 | 3 | 0.39 | 61.1% | 0.049 |
| f31539 | 2,784 | 1 | 0.98 | 1.1% | 0.367 |
| f44468 | 195,684 | 3 | 0.37 | 29.8% | 0.049 |
| f48977 | 181,600 | 41 | 0.42 | 3.2% | 0.000 |
| f52597 | 199,846 | 4 | 0.53 | 14.9% | 0.018 |
| p112609 | 199,633 | 1 | 0.41 | 59.7% | 0.367 |
| p149493 | 199,970 | 1 | 0.93 | 8.5% | 0.367 |
| p286302 | 199,862 | 1 | 0.79 | 18.5% | 0.367 |
| p293166 | 141,166 | 10 | 0.42 | 10.0% | 0.000 |
| p337946 | 199,469 | 1 | 0.46 | 53.3% | 0.367 |
| p697989 | 196,785 | 1 | 0.70 | 26.1% | 0.367 |
| p746454 | 80,685 | 1 | 0.86 | 13.4% | 0.367 |
| p94902 | 178,320 | 2 | 0.00 | 98.3% | 0.134 |
