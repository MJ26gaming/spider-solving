# Early starts at equal numbers of beam states

Written by `tools/budget_table.py`. **Exploratory.** 1.6 million states of beam width per deal (the single beam: 1 million). Row 1 has fewer than 200 positions in some deals.

| Starts after | width x starts | fresh, 73 | resistant, 42 | starts that win | GPU seconds |
|---|---|---:|---:|---:|---:|
| one beam, no early start | 1,000,000 x 1 | 64 | 0 | 55.7% | 500 |
| row 1 | 8,000 x 200 | 56 | 5 | 28.1% | 270 |
| row 2 | 8,000 x 200 | 66 | 21 | 21.2% | 537 |
| row 3 | 8,000 x 200 | 66 | 20 | 13.4% | 481 |
| row 4 | 8,000 x 200 | 50 | 10 | 7.2% | 346 |
| row 5 | 8,000 x 200 | 24 | 7 | 2.2% | 194 |
| row 3 | 500 x 3,200 | 59 | 9 | 3.0% | 375 |
| row 3 | 2,000 x 800 | 62 | 17 | 7.4% | 428 |
| row 3 | 32,000 x 50 | 66 | 15 | 20.6% | 519 |

Expected deals won (of 115) with only k of the starts, row 3 unless named:

| k | row 1 | row 2 | row 3 | row 4 |
|---:|---:|---:|---:|---:|
| 1 | 26.4 | 23.2 | 15.4 | 8.1 |
| 5 | 47.0 | 48.5 | 37.9 | 21.8 |
| 10 | 52.2 | 58.6 | 48.5 | 29.4 |
| 25 | 56.8 | 69.0 | 61.1 | 39.8 |
| 50 | 58.8 | 75.5 | 69.2 | 47.6 |
| 100 | 59.9 | 81.3 | 76.9 | 54.3 |
| 200 | 61.0 | 87.0 | 86.0 | 60.0 |

All five rows together (five times the cost): 101 of 115.
