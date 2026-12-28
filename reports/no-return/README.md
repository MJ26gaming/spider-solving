# Points of no return and decisive mistakes

Exploratory. Theory and method: [`docs/no_return.md`](../../docs/no_return.md). Nothing here changes a frozen result.

Two sets of complete wins, one per deal: 176 **hard** deals (open after the million-deal studies, won later) and 311 **ordinary** deals (of 320 fresh ones, won by a beam of width 500). Every position on them has a verified win. Every other legal move was tested.
The two sets were chosen by difficulty. They are not random samples of all positions, and the hard wins come from stronger searches.

**Read the tables with care.**
"Proved losing" means a certificate or a closed listing of at most 30 positions. OPEN means unknown. The moves known to win are mostly the moves of the winning line, so they were picked by a solver that has preferences of its own. An odds ratio describes provable mistakes against known good moves; it is not a cause.

## Files

| File | Content |
|---|---|
| `lines_*.txt` | `id deck winning-line`; ids: p primary, r replication, e ordinary |
| `mistakes_*.csv.gz` | one row per proved mistake: position = first `at` moves of the line; the losing move; the move of the line; proof; features |
| `pairs_*.csv.gz` | positions with irreversible successors of both kinds, winning and proved losing |
| `intervals.csv` | every stored failed line: last position with a win in hand, first position proved lost |
| `interval_ends.txt.gz` | decks; `WIN id line position \| moves so far \| winning continuation`; `LOSS id line position \| moves so far` |
| `closed_lines.txt` | failed lines closed to one move |
| `defer.tsv` | the 12 completed runs that lose, with and without the automatic removal |

A row is kept only if `certify/winless.c` also proved the position lost. For the hard set 8 of 8,248 rows lack that second proof and are left out: the checker gave no answer in 15 minutes. None was contradicted.


## Where the stored failed lines turned

886 stored lines of 176 deals that were won later (`tools/turning`, at most 150 s per deal). Position 0 is the deal.

| | |
|---|---:|
| Lines without any position proved lost | 676 |
| Lines with a win at one end and a proof of loss at the other | 210, of 109 deals |
| Unknown positions in between: median (middle half) | 37 (27 to 65) |
| Irreversible moves in between: median | 31 |
| Closed to a single move | **1**, and 3 more in a second pass (below) |

All 206 different positions at the lost end have a second proof by `certify/winless.c`; every win is replayed. The gap is wide mostly because of its lower end: in 201 of 210 lines the last position known to be winnable lies on a win that was stored before, and beams and listings from later positions moved it in only 9. Every loss end comes from the certificate, none from a closed listing.
The 16 narrowest gaps then got up to 20 minutes per deal. Three more closed. All four (`closed_lines.txt`: position, winning continuation, losing move; both ends checked again) come after the last stock row:

| Deal (replication) | Last winnable | First lost | The decisive move |
|---|---:|---:|---|
| 384704 | 115 | 116 | Q♥ to A♥ go onto K♥, off a Q♣ they were dealt on: **the move completes a run** |
| 328722 | 35 | 36 | 7♠ goes onto 8♣, off a 10♥ |
| 435215, line R3 | 125 | 126 | A♣ goes into the only empty column, off a 9♥ |
| 435215, line R4 | 129 | 130 | the same move in a sister line |

The narrowest gaps still open hold 2 (750054), 3 (301926, 773794) and 4 (948832) irreversible moves.
So for lines that really failed, the decisive move is known in four cases from three deals, too few for statistics. The thousands of single-move examples come from winning lines and the moves *not* played there. `intervals.csv` and `interval_ends.txt.gz` hold the first pass.

## How much of OPEN is only lack of effort?

A sample was tested again with 100 times the listing (3,000 positions) and a beam of width 2,000: every 41st position of 88 hard lines, every 101st of 98 ordinary ones.

| Moves OPEN in the first pass | Now known to win | Now proved losing | Still open |
|---|---:|---:|---:|
| Hard deals, 809 | 259 | 6 | 544 |
| Ordinary deals, 931 | 915 | 0 | 16 |

No earlier verdict was contradicted. In the ordinary sample no irreversible move at all is proved losing (0 of 1,209) and 16 are open, so at least 98.7% of the sampled moves keep the win. On ordinary deals OPEN mostly meant too little effort. On hard deals the question stays open for 40% of the sampled irreversible moves, most of them before row 1, where neither side has a tool: too early for the certificate, too hard for the beam.

## Hard deals (won only after many attempts)

176 winning lines, 30302 positions, 687469 legal moves, 95161 of them irreversible: 31012 known to keep the win, 8248 **proved to lose it**, 55901 open.

| Stage | Positions | Irreversible moves | Proved losing | Open | Rows proved losing | Positions where the row is proved losing | Positions with another proved losing move | Positions with one move left: all others proved losing |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| before row 1 | 694 | 2802 | 32 | 1821 | 24 | 3.5% | 8 | 2 |
| after row 1 | 856 | 3586 | 34 | 2499 | 8 | 0.9% | 13 | 3 |
| after row 2 | 1286 | 5654 | 30 | 4074 | 21 | 1.6% | 7 | 0 |
| after row 3 | 1960 | 8440 | 188 | 6054 | 121 | 6.2% | 49 | 0 |
| after row 4 | 4193 | 16657 | 1741 | 10864 | 1411 | 33.7% | 241 | 2 |
| after row 5 | 21313 | 58022 | 6223 | 30589 | 0 | 0.0% | 4153 | 7 |

Kinds of irreversible moves other than rows: turns a face-down card 1148 losing, 14320 winning, 15797 open; lifts cards off a face-up card they were dealt on 5510 losing, 14321 winning, 33595 open; completes a run 12 losing, 1982 winning, 845 open.

**A. All irreversible moves.** 3685 positions of 175 deals; 5136 losing and 5576 winning moves.

| Feature of the move | Among proved losing | Among winning | Odds ratio | 95% interval |
|---|---:|---:|---:|---|
| Deals a stock row | 21.6% | 0.2% | 124.76 | 69.19 to 297.05 |
| Fills an empty column | 35.4% | 18.8% | 217.54 | 103.11 to 1391.91 |
| Turns a face-down card | 11.5% | 38.5% | 0.17 | 0.13 to 0.21 |
| Lifts cards off a face-up card they were dealt on | 66.8% | 60.8% | 1.13 | 0.96 to 1.31 |
| Completes a run | 0.0% | 1.0% | 0.00 | 0.00 to 0.00 |

**B. Without stock rows.** 2689 positions of 174 deals; 4012 losing and 4014 winning moves.

| Feature of the move | Among proved losing | Among winning | Odds ratio | 95% interval |
|---|---:|---:|---:|---|
| Moves onto the same suit | 6.8% | 34.5% | 0.15 | 0.12 to 0.19 |
| Moves onto another suit | 47.9% | 39.4% | 2.48 | 2.10 to 2.93 |
| Fills an empty column | 45.3% | 26.1% | 217.54 | 93.52 to 1480.60 |
| Turns a face-down card | 14.7% | 41.8% | 0.22 | 0.18 to 0.27 |
| Completes a run | 0.0% | 1.2% | 0.00 | 0.00 to 0.00 |
| Empties a column | 0.0% | 0.0% | 0.00 | 0.00 to 0.00 |
| Covers the only open card of its rank | 50.9% | 41.3% | 2.53 | 2.09 to 3.14 |

**Release of the row.** Moves of the line made while the row is proved losing: 1449; after 229 of them it is no longer proved losing.

| The move | The 229 releasing moves | The 1220 others |
|---|---:|---:|
| Turns a face-down card | 22.3% | 21.0% |
| Lifts cards off a face-up card they were dealt on | 40.2% | 47.5% |
| Completes a run | 0.0% | 0.3% |
| Fills an empty column | 0.0% | 0.0% |
| Can be undone | 37.6% | 31.3% |

Rank of the card uncovered by the releasing move (- = column emptied): - 0, A 8, 2 18, 3 22, 4 24, 5 9, 6 22, 7 14, 8 20, 9 19, T 20, J 15, Q 23, K 15

### Hard deals

Share of losing moves, bounds averaged over deals (95% interval over deals):

| Stage | Positions | All legal moves: at least | at most | Irreversible moves only: at least | at most |
|---|---:|---|---|---|---|
| before row 1 | 694 | 0.26% (0.00% to 0.79%) | 49.18% (45.74% to 52.60%) | 0.47% (0.00% to 1.29%) | 55.85% (52.26% to 59.17%) |
| after row 1 | 856 | 0.32% (0.05% to 0.71%) | 41.14% (37.90% to 44.20%) | 0.40% (0.07% to 0.86%) | 54.19% (50.49% to 57.74%) |
| after row 2 | 1286 | 0.32% (0.11% to 0.63%) | 42.22% (39.38% to 45.07%) | 0.44% (0.13% to 0.91%) | 59.97% (56.62% to 63.23%) |
| after row 3 | 1960 | 0.87% (0.47% to 1.31%) | 39.89% (37.44% to 42.38%) | 1.77% (0.93% to 2.80%) | 63.71% (60.72% to 66.49%) |
| after row 4 | 4193 | 4.76% (3.83% to 5.86%) | 34.10% (32.14% to 36.03%) | 10.46% (8.51% to 12.51%) | 69.98% (67.56% to 72.24%) |
| after row 5 | 21313 | 1.79% (1.63% to 1.95%) | 9.49% (9.12% to 9.86%) | 10.29% (9.48% to 11.17%) | 58.20% (57.33% to 59.07%) |
| all | 30302 | 2.06% (1.89% to 2.24%) | 17.25% (16.75% to 17.72%) | 9.47% (8.71% to 10.27%) | 62.25% (61.45% to 63.08%) |

Positions with at least two legal moves: 30183. Exactly one move keeps the win: **14 proved** (10 deals); at least two moves keep it: 29533 proved; unknown: 636.
The one move: lifts dealt cards 9, turns a card 4, undoable 1. Undoable moves available at a position: none 1234, one 1122, two or more 27827.
Losing moves: 8248 rows, 6645 different ones per segment, in 4003 segments of 176 deals. The tenth of these deals with most rows holds 20% of them.

| Feature (irreversible moves, no stock rows) | Odds ratio, every row | Once per segment | Once per segment, equal weight per deal | 95% interval of the last |
|---|---:|---:|---:|---|
| Same suit | 0.15 | 0.13 | 0.12 | 0.10 to 0.15 |
| Other suit | 2.48 | 2.02 | 1.93 | 1.66 to 2.28 |
| Fills an empty column | 217.54 | 7.22 | 5.07 | 3.94 to 6.53 |
| Turns a card | 0.22 | 0.27 | 0.27 | 0.23 to 0.33 |
| Covers the only open card of its rank | 2.53 | 1.38 | 1.29 | 1.10 to 1.52 |

## Ordinary deals (won by the first narrow beam)

311 winning lines, 56318 positions, 1526849 legal moves, 246241 of them irreversible: 58187 known to keep the win, 616 **proved to lose it**, 187438 open.

| Stage | Positions | Irreversible moves | Proved losing | Open | Rows proved losing | Positions where the row is proved losing | Positions with another proved losing move | Positions with one move left: all others proved losing |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| before row 1 | 12534 | 46835 | 0 | 34238 | 0 | 0.0% | 0 | 0 |
| after row 1 | 8733 | 34171 | 0 | 26926 | 0 | 0.0% | 0 | 0 |
| after row 2 | 8635 | 32851 | 0 | 26426 | 0 | 0.0% | 0 | 0 |
| after row 3 | 9632 | 37449 | 23 | 29965 | 23 | 0.2% | 0 | 0 |
| after row 4 | 8996 | 38644 | 360 | 30401 | 343 | 3.8% | 9 | 0 |
| after row 5 | 7788 | 56291 | 233 | 39482 | 0 | 0.0% | 177 | 0 |

Kinds of irreversible moves other than rows: turns a face-down card 22 losing, 23055 winning, 36542 open; lifts cards off a face-up card they were dealt on 228 losing, 31314 winning, 118036 open; completes a run 0 losing, 3104 winning, 1609 open.

**A. All irreversible moves.** 365 positions of 78 deals; 402 losing and 556 winning moves.

| Feature of the move | Among proved losing | Among winning | Odds ratio | 95% interval |
|---|---:|---:|---:|---|
| Deals a stock row | 60.4% | 0.0% | inf | – |
| Fills an empty column | 17.7% | 8.3% | inf | – |
| Turns a face-down card | 4.0% | 19.1% | 0.09 | 0.01 to 0.21 |
| Lifts cards off a face-up card they were dealt on | 35.6% | 77.3% | 0.19 | 0.08 to 0.32 |
| Completes a run | 0.0% | 6.3% | 0.00 | 0.00 to 0.00 |

**B. Without stock rows.** 122 positions of 33 deals; 159 losing and 172 winning moves.

| Feature of the move | Among proved losing | Among winning | Odds ratio | 95% interval |
|---|---:|---:|---:|---|
| Moves onto the same suit | 10.7% | 44.2% | 0.15 | 0.03 to 0.32 |
| Moves onto another suit | 44.7% | 29.1% | 3.26 | 1.98 to 6.00 |
| Fills an empty column | 44.7% | 26.7% | inf | – |
| Turns a face-down card | 10.1% | 29.1% | 0.20 | 0.03 to 0.49 |
| Completes a run | 0.0% | 2.9% | 0.00 | 0.00 to 0.00 |
| Empties a column | 0.0% | 0.0% | – | – |
| Covers the only open card of its rank | 55.3% | 43.0% | 3.55 | 1.66 to 8.50 |

**Release of the row.** Moves of the line made while the row is proved losing: 302; after 69 of them it is no longer proved losing.

| The move | The 69 releasing moves | The 233 others |
|---|---:|---:|
| Turns a face-down card | 15.9% | 9.9% |
| Lifts cards off a face-up card they were dealt on | 50.7% | 57.5% |
| Completes a run | 5.8% | 3.4% |
| Fills an empty column | 0.0% | 0.0% |
| Can be undone | 30.4% | 31.3% |

Rank of the card uncovered by the releasing move (- = column emptied): - 0, A 9, 2 4, 3 3, 4 4, 5 3, 6 5, 7 10, 8 3, 9 7, T 7, J 6, Q 7, K 1

### Ordinary deals

Share of losing moves, bounds averaged over deals (95% interval over deals):

| Stage | Positions | All legal moves: at least | at most | Irreversible moves only: at least | at most |
|---|---:|---|---|---|---|
| before row 1 | 12534 | 0.00% (0.00% to 0.00%) | 31.02% (29.77% to 32.28%) | 0.00% (0.00% to 0.00%) | 69.79% (68.58% to 70.95%) |
| after row 1 | 8733 | 0.00% (0.00% to 0.00%) | 24.21% (23.02% to 25.35%) | 0.00% (0.00% to 0.00%) | 77.16% (76.13% to 78.11%) |
| after row 2 | 8635 | 0.00% (0.00% to 0.00%) | 21.06% (20.13% to 22.04%) | 0.00% (0.00% to 0.00%) | 78.90% (77.94% to 79.89%) |
| after row 3 | 9632 | 0.04% (0.01% to 0.08%) | 19.76% (18.90% to 20.67%) | 0.07% (0.02% to 0.15%) | 79.10% (78.28% to 79.88%) |
| after row 4 | 8996 | 0.28% (0.19% to 0.39%) | 20.59% (19.51% to 21.64%) | 0.93% (0.58% to 1.34%) | 78.42% (77.75% to 79.11%) |
| after row 5 | 7788 | 0.08% (0.05% to 0.12%) | 14.10% (13.52% to 14.69%) | 0.43% (0.26% to 0.65%) | 64.51% (63.77% to 65.20%) |
| all | 56318 | 0.09% (0.06% to 0.12%) | 19.63% (19.36% to 19.92%) | 0.37% (0.24% to 0.52%) | 75.81% (75.44% to 76.20%) |

Positions with at least two legal moves: 56305. Exactly one move keeps the win: **0 proved** (0 deals); at least two moves keep it: 55728 proved; unknown: 577.
The one move: . Undoable moves available at a position: none 1296, one 1266, two or more 53743.
Losing moves: 616 rows, 497 different ones per segment, in 413 segments of 85 deals. The tenth of these deals with most rows holds 35% of them.

| Feature (irreversible moves, no stock rows) | Odds ratio, every row | Once per segment | Once per segment, equal weight per deal | 95% interval of the last |
|---|---:|---:|---:|---|
| Same suit | 0.15 | 0.11 | 0.06 | 0.01 to 0.13 |
| Other suit | 3.26 | 3.11 | 3.29 | 1.79 to 7.04 |
| Fills an empty column | inf | 5.33 | 3.56 | 1.57 to 12.33 |
| Turns a card | 0.20 | 0.18 | 0.10 | 0.02 to 0.23 |
| Covers the only open card of its rank | 3.55 | 1.55 | 1.31 | 0.69 to 2.52 |

## Do simple move penalties improve the search?

No. The features of decisive mistakes were turned into penalties for irreversible moves in the choice among candidates (`move_penalties.patch`, not part of the solver). Beam of width 250; all settings generate within 6% as many positions as the plain beam.

Development, 3,000 deals of stream `mist-dev`; the plain beam solves 2,700:

| Penalty | Solved | Only with it | Only without | p |
|---|---:|---:|---:|---:|
| Mixed suit 50 | 2,714 | 103 | 89 | 0.35 |
| Covering the only open card of a rank 25 | 2,709 | 82 | 73 | 0.52 |
| the same 50 | 2,707 | 96 | 89 | 0.66 |
| the same 100 | 2,687 | 122 | 135 | 0.45 |
| Any irreversible move 50 | 2,700 | 90 | 90 | 1 |
| Filling an empty column 100 | 2,672 | 88 | 116 | 0.06 |
| the same 300 | 2,463 | 96 | 333 | < 0.001 |
| Three together (50, 100, 25) | 2,667 | 106 | 139 | 0.04 |

**Prospective check**, comparison fixed before the run: mixed suit 50 against none on 10,000 fresh deals (`mist-val`): 8,975 against 8,978 solved, 359 only with, 362 only without, p = 0.94; difference −0.03 points (95%: −0.56 to 0.50).

The present evaluation already ranks a winning irreversible move above a proved losing one of the same position in 76% of pairs on hard deals and 92% on ordinary ones (deals weighted equally); the penalties raise the first to 78% at best. Filling an empty column goes with proved mistakes and yet must not be avoided. The table describes mistakes the certificate can see, late in the game. It is no guide to what the beam gets wrong early.
