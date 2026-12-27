# H5: a sufficient condition for victory

**Kinds of statement on this page.** The theorem is a mathematical argument, written out below, not formally verified. The construction is a program; every line it produced was checked by a separate verifier. The usefulness figures are measurements.

## Statement

Ruleset `spider4-strict-v1`. A *chain* is a column in which every card is exactly one rank below the card under it, in any mix of suits.

> **Theorem.** Suppose that in a position reached by legal play
> 1. the stock is used up,
> 2. no card lies face down,
> 3. every non-empty column is a single chain,
> 4. at least one column is empty.
>
> Then the position can be won, in at most 36(q - 1) + 9 further moves, where q >= 1 is the number of runs not yet completed.

The condition is about ranks, face-down cards and empty columns only. Suits play no part in it.

## Proof

**Counting.** Completed runs take one card of each rank from one suit. So q cards of every rank remain, and each suit has equally many cards of rank k and of rank k + 1 for every k.

Write *k-run* for a suited sequence k, k-1, ..., ace at the end of a column. A k-run may be moved as one unit onto any open card of rank k + 1, or to an empty column.

**Claim C(k), for k = 1, ..., 12:** by legal moves we can reach a position satisfying 1 to 4 in which every card of rank k begins a k-run.

*C(1).* An ace is the lowest rank, so in a chain it is the last card. It is a 1-run.

*C(k) implies C(k + 1), for k <= 11.* There are q k-runs and q cards of rank k + 1.

(a) *Put every k-run on a card of rank k + 1.* In a chain the only card that can lie on a card of rank k + 1 is one of rank k, which begins a k-run. So a card of rank k + 1 either carries a k-run or is the open last card of its column.
If some k-run does not lie on a card of rank k + 1, it is the first card of its chain, that is, it fills its whole column. Then at most q - 1 cards of rank k + 1 carry k-runs, so one is open. Move the run onto it. This is legal, keeps every column a chain
and empties a column. Repeat; the number of such runs falls each time.

(b) *Correct the suits.* Now every card of rank k + 1 carries exactly one k-run. Suppose card x of suit s carries a run of another suit. Suit s has as many k-runs as cards of rank k + 1, and x does not carry one of them,
so some k-run of suit s lies on a card y whose suit is not s. With the empty column: move the run on x to the empty column, the run on y onto x, and the first run from the empty column onto y. All three moves are legal, all columns are chains again,
and the empty column is empty again. Now x carries its own suit, and no correct pair was broken, since neither x nor y was correct. After at most q - 1 exchanges only one card could be wrong, and by the counting it is not.

So every card of rank k + 1 begins a (k + 1)-run.

*End.* Apply (a) and (b) once more with k = 12. Each king then carries the 12-run of its own suit. That is a complete run, which leaves the table at once. When the last one leaves, all eight runs are done.

**Runs that complete early.** A move in (a) or (b) can complete a run for *any* k, for example at k = 1 when an ace goes onto a column K, ..., 2 of its suit. The run then leaves at once. It is the whole target column, because a king is always the first card of a chain. It takes one card of every rank, all of one suit, so the counting above still holds with q smaller by one,
every remaining card of rank k still begins a k-run, no column loses its form and no empty column is lost. In an exchange the other card concerned lies in another column, so the remaining moves stay legal. The full argument, step by step, is in `descending_theorem.md` (Lemma R), which proves a stronger theorem.

**Number of moves.** Step (a) fills no column and empties one each time, so it happens at most 9 times in all. Step (b) needs at most 3(q - 1) moves for each of 12 ranks. ∎

## What does not follow

- The condition is sufficient, not necessary. A position that fails it may still be winnable.
- It is a property of a *reachable position*. That some deal can reach such a position is what a search still has to show. Once shown, the deal is winnable.
- With stock left the theorem does not apply. The empty column must be filled before a deal, and the counting fails for cards still in the stock.
- Conditions 3 and 4 cannot simply be dropped: with no empty column step (b) has no room.

## The construction as a program

`core/include/spider/finish.hpp`. `ready` tests the condition, `sortChains` carries out the proof. `finish` starts earlier: it tries greedily to bring other positions with an empty stock into the theorem's form, including some with face-down cards.
Its failure means nothing. Its success is a complete winning line.

Tests: 350,000 random positions satisfying the condition, all won by the construction and replayed by the reference engine. All 4,235 completed lines below were replayed from the first card by the separate verifier.

## Measured usefulness

**Population: winning lines of the frozen primary study** (exploratory analysis of finished results; the frozen numbers are not affected). Up to 1,000 random lines from each beam step. Three numbers in a cell are the 10th percentile, median and 90th percentile.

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

- **Earliest stock stage:** always the last one, by definition, because the condition requires an empty stock. The useful question is how soon after the last row: the program succeeds at once in 67% of the easiest lines and 21% of the hardest.
- **As stated, the theorem comes late:** two runs left and about four moves to go. Winning lines tidy up only at the end. The greedy extension reaches back to about five runs left.
- The construction's lines are longer than the search's. It proves winnability; it does not look for short solutions.

## Effect on search effort

**Population: `dev` deals 0 to 999** (development data). One beam run per deal; beside it, every position kept after the last stock row is offered to the finisher, so both columns share the same random choices.

| Beam width | Deals | Won by the beam alone | Finisher succeeds | Finisher only | Beam only | Positions expanded until solved, beam | with finisher | Reduction, paired deals | Finisher time per call | Finisher share of time |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 50 | 1,000 | 68.2% | 68.3% | 1 | 0 | 12,094 | 10,829 | 10.5% | 3,041 ns | 2.72% |
| 200 | 1,000 | 91.2% | 91.2% | 0 | 0 | 48,608 | 44,213 | 9.0% | 3,389 ns | 0.97% |
| 1000 | 110 | 98.2% | 98.2% | 0 | 0 | 241,411 | 221,883 | 8.1% | 3,610 ns | 0.18% |

- **The saving is modest: 8 to 10% of the positions expanded.** The finisher found one extra win in 2,110 runs. Most effort is spent before the last stock row, where the condition cannot apply.
- The test is cheap. A static check takes nanoseconds, a full attempt 3 to 10 microseconds, under 3% of the search time.
- The width 1,000 row covers the first 110 deals to finish within a time limit, which favours easy deals.
- So H5 is useful as an early stop and as a clean proof of victory. It does not by itself resolve hard deals. Whether it helps when built into the scoring was not tested.
