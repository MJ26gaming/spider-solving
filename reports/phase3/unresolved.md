# Deals the frozen run left unresolved

| Now | Deals |
|---|---:|
| open | 72 |
| won later (research-archive) | 64 |
| won later (research-archive-2) | 25 |
| proven lost (enumeration to the first event) | 5 |
| proven lost (structural rule) | 3 |

## The 72 open deals

| Most empty columns at once in any search | Deals |
|---|---:|
| 0 | 3 |
| 1 | 23 |
| 2 | 42 |
| 3 | 3 |
| 4 | 1 |

| Most completed runs | Deals |
|---|---:|
| 0 | 27 |
| 1 | 32 |
| 2 | 11 |
| 3 | 2 |

| Earliest stage (stock deals made) of the first event | proven bound | found |
|---|---:|---:|
| 0 | 0 | 0 |
| 1 | 2 | 1 |
| 2 | 15 | 3 |
| 3 | 26 | 5 |
| 4 | 24 | 9 |
| 5 | 5 | 51 |
| not found | | 3 |

## First empty column against difficulty (all deals of the study)

| Won at beam width | Deals | Stock deals before the first event, mean | Proven minimum, mean | Opens before any stock deal | Opens at stage 4 or 5 |
|---|---:|---:|---:|---:|---:|
| 200 | 885,008 | 0.40 | 0.22 | 72.8% | 0.9% |
| 2,000 | 103,280 | 1.06 | 0.70 | 36.6% | 3.3% |
| 16,384 | 9,853 | 1.96 | 1.22 | 10.8% | 11.7% |
| 131,072 | 1,455 | 2.74 | 1.61 | 3.7% | 27.4% |
| 1,000,000 | 235 | 3.38 | 1.87 | 1.3% | 46.8% |
| won later | 89 | 3.96 (earliest found) | 2.20 | 0.0% | 74.2% |
| open | 72 | 4.54 (earliest found, 69 deals) | 2.08 | 0.0% | 87.0% |

The proven minimum here uses 3,000 abstract states for every deal, so that groups are comparable. The tables above use the stronger bounds.

## Deck features (mean, no search involved)

| Feature | won at 200 (n=20,000) | won at 2,000 (n=20,000) | won at 16,384 (n=9,853) | won at 131,072 (n=1,455) | won at 1,000,000 (n=235) | won later (n=89) | open (n=72) | proven lost (n=8) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| placeable cards, initial tops | 4.05 | 3.39 | 2.83 | 2.47 | 2.37 | 2.28 | 2.36 | 2.12 |
| placeable cards, all six rows | 24.04 | 22.13 | 20.75 | 19.75 | 19.58 | 18.24 | 18.33 | 18.38 |
| poorest row | 2.25 | 1.83 | 1.52 | 1.30 | 1.37 | 0.82 | 1.12 | 1.12 |
| same-suit neighbours, all rows | 9.02 | 8.23 | 7.72 | 7.43 | 7.37 | 6.74 | 7.28 | 7.88 |
| kings on top or in stock rows | 4.62 | 4.61 | 4.73 | 4.93 | 5.30 | 5.13 | 5.39 | 6.12 |
| aces in the six rows | 4.61 | 4.73 | 4.90 | 5.10 | 5.21 | 5.06 | 5.53 | 5.25 |
| distinct ranks per row (mean) | 7.41 | 7.21 | 7.06 | 6.97 | 6.96 | 6.87 | 6.87 | 6.90 |
| kings at the bottom of a column | 0.77 | 0.73 | 0.68 | 0.59 | 0.56 | 0.56 | 0.54 | 0.12 |
| kings hidden above the bottom | 2.61 | 2.66 | 2.59 | 2.48 | 2.14 | 2.30 | 2.07 | 1.75 |

'Placeable cards': in the ten initial tops and each stock row, how many cards could sit on another card of the same row, counted by rank, summed over six rows. Groups above 20,000 deals are sampled.

![Stock deals before the first empty column, and placeable cards](mechanism.png)
