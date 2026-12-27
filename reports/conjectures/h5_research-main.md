Source: `research-main`, 4,235 winning lines (at most 1,000 per beam step, random). Each cell with three numbers: 10th percentile / median / 90th percentile.

| Measure | Step 0 (1,000) | Step 1 (1,000) | Step 2 (1,000) | Step 3 (1,000) | Step 4 (235) |
|---|---:|---:|---:|---:|---:|
| **Theorem as stated**: lines that ever satisfy it | 100.0% | 100.0% | 100.0% | 100.0% | 100.0% |
| Cards remaining then | 13 / 26 / 39 | 13 / 26 / 39 | 13 / 26 / 39 | 13 / 26 / 39 | 13 / 26 / 39 |
| Moves remaining in the original line | 1 / 3 / 6 | 1 / 3 / 6 | 1 / 4 / 6 | 2 / 4 / 6 | 2 / 4 / 6 |
| **Constructive program**: lines it completes | 100.0% | 100.0% | 100.0% | 100.0% | 100.0% |
| Cards remaining at first success | 52 / 65 / 78 | 52 / 65 / 78 | 52 / 65 / 78 | 52 / 65 / 78 | 52 / 65 / 65 |
| Cards still face down | 0 / 0 / 8 | 0 / 1 / 9 | 0 / 5 / 11 | 0 / 7 / 13 | 0 / 9 / 14 |
| Moves remaining in the original line | 15 / 21 / 31 | 14 / 19 / 31 | 13 / 21 / 32 | 13 / 24 / 34 | 15 / 26 / 36 |
| Moves the construction uses instead | 29 / 64 / 140 | 26 / 58 / 132 | 25 / 64 / 146 | 27 / 74 / 151 | 33 / 87 / 171 |
| Success right after the last stock row | 66.9% | 62.7% | 44.6% | 30.6% | 20.9% |
| Share of the line's moves saved from search | 12.3% | 11.6% | 12.3% | 13.7% | 15.1% |
| Static test, ns per position (mean) | 7 | 5 | 3 | 15 | 5 |
| Failed attempt, ns (mean) | 10,409 | 8,030 | 3,914 | 5,733 | 8,722 |
| Successful construction, ns (median) | 10,936 | 9,994 | 10,249 | 11,406 | 12,283 |
