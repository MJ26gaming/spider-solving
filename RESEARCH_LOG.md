# Research log

## 2026-12-26: initial milestone

**Origin of the ">99.9%" figure.** plspider, 31,998 of 32,000 deals from one LCG family. Solvitaire's independent sample
(9,731 of 10,000 solved, rest unresolved) establishes only about 97%. Details in `docs/literature.md`.

**Rules validated externally.** All 40,508 published plspider wins replay; 442 of them (283 games with no other win) need finished runs
to stay on the table, which our ruleset forbids. Our solver won all 283 under strict rules (281 at GPU width 1000 or 8000 in 7 s, 2 at 65,536).
Together with proofs for 1748 and 14934 the corpus is settled under strict rules: 31,998 winnable, 2 lost, 0 unknown.
The other 31,715 games rest on plspider's published lines, replayed here.

**First beam won nothing.** Completing a run scored 500 but forfeited about 1,100 of sequence bonus. Raising it to 2,000 took width 1000 from 0% to 90%.

**Weight tuning (training deals only).** Separable CMA-ES on solve rate of a narrow beam, then two refinements (CPU width 40, GPU width 150), averaged.
Width 1000 on 1,024 training deals: 91.7% -> 97.0% after the first run. Width 200 on 4,096: 87.4% (first run) -> 88.8% (average, now default).
Further runs of the same kind gave little; the linear feature set looks close to exhausted.
The first GPU tuning run was discarded: large scores saturated the selection histogram (fixed by doubling the bins).

**Speed.** Rejecting children by score before hashing gave 11%. The profile is flat afterwards (mobility about 25%, board loading and rescoring about 30%).
`-march=native` gives no measurable gain over a portable Clang build. Workers scale linearly to 8; 16 threads give 1.36 times 8.

**Search shape** (width 100, 600 training deals): patience 4 / 8-ish / 12 / 20 gives 77.3 / - / 79.2 / 79.2%; noise and end patience make no clear difference; doubling
width gives +9 points. Patience set to 8.

**Algorithms** (200 dev deals, 1 s each): greedy 0%, best-first 3.5%, DFS 19.5%, single beam of 1000 97.5%, multistart 99.0%, widening portfolio 99.5%.
Greedy, DFS and best-first use weights tuned for the beam, so they are baselines, not fair optimised competitors.

**Development set.** CPU: 9,996 of 10,000 in 953 s wall, 1.46 CPU h, most of it spent on the last 10 deals. GPU: 9,993 in 94 s. Combined with wider beams: 9,997.
Unresolved: 2309, 2464, 7539. No search ever emptied a column in these (30,000-wide beam), so they are probably lost. Not proven.

**Validation set, used once.** GPU pipeline fixed beforehand: 9,999 of 10,000 in 96 s. Unresolved: 1832.

**Unwinnable deals.** The structural certificate proves 80 of 30,000,000 `explore` deals lost (`data/losses_explore.txt`), all confirmed by the Python version.
A first version of the certificate was too weak (missed 14934) because it let a dealt card travel with a card it could never be joined to.
In the LCG family the count is 106 in 30,000,000, so two such deals among the first 32,000 was chance.

**Tried without success.** Exhaustive and hybrid proof search on 2309, 2464, 7539: over 33 million states and not closed (reachable states grow
from 2-85 before the first deal to more than 15 million by the third or fourth). The capacity certificate finds no extra losses among 1.6 million initial deals.

**Not done.** Machine learning beyond linear weights (phase 7), GPU energy, CPU energy (RAPL is root-only), intra-deal CPU parallelism.

## 2026-12-27: audit, primary study, loss proofs

**Audit before the freeze.** `docs/audit.md`. The freeze did not cover start, batch size, runner, verifier or binaries, and was not rechecked on resume; fixed. Overflows were only summed on stderr; now stored per attempt.
Candidate overflow at width 1,000,000 removed with `--fanout 40`.

**Primary study.** 999,831 of 1,000,000 won, 3 proven lost, 166 unknown; 2.65 h. All wins replayed in Python. `reports/research-main/`.

**Exploratory work on the 169 deals.** Second million-wide beam: 2 wins. Archive search: 64 in 45 s per deal, then 25 of 97 in 120 s with K = 4 and width 500. Enumeration: 5 losses. Left: 72. `reports/phase3/`.

**Correction.** The entry of 2026-12-26 called 2309, 2464 and 7539 "probably lost" because no beam emptied a column. Wrong: all three can empty one, and 7539 is won, as is validation 1832.
The estimate of 100 to 300 losses per million had no support and is withdrawn. Lower bound from proofs: 8 in this million. Upper: 80.

**Losses beyond the structural rule.** Listing all play up to the first emptied column, with the structural rule dropping dead positions after each stock row, closes 5 research deals, the smallest after 5 positions.
Applying the rule inside a stage as well closed the largest with 19.9 million positions, where the older version had run out of memory. Capacity and chain rules were too slow to help here. Confirmed by a separate Python program.

**Chain rule.** Adds no initial loss, but its bound on when a column can first open holds on all 999,831 winning lines and tracks difficulty.

**Shuffle of the plspider family.** No bias found; `reports/shuffle/origin.md`. The two losses in its first 32,000 games are most simply luck.

**GPU profile.** I had suspected table clearing per level; it is 1 to 2%. The real waste was one runtime call per deal when clearing tables between stages: 39% of time at width 200. Batched: 1.64 times faster there, about 15% for a whole study (estimate).
Larger duplicate tables remove crowding but win nothing. `reports/gpu-profile/`.

**GPU structural screen.** Same 262 losses as the CPU in 100 million deals, 4.7 against 7.8 million deals/s. Kept as a negative result.

**Resources.** Whole-machine memory peaked at 26.2 GiB during the study because my proof searches ran beside it. The project's share was not logged; later runs were capped with `ulimit -v`.

## 2026-12-27, later: replication started, classification of lost deals

**Billion-deal structural screen.** 2,618 losses, all confirmed twice. `reports/structural-billion/`.

**A lemma was wrong.** The first dead-stock lemma overlooked that a dealt card can land on the next card of its suit and travel with it. The milestone search won nine deals it called lost. Repaired with two more conditions; `docs/proofs.md`.

**H1 is false for natural deals.** Five random deals can empty a column and are proven lost. One, 5793627660, by complete listing without pruning. `reports/natural/`.

**H2 to H4 are false as universal statements,** by constructed deals. `reports/conjectures/`.

**H5.** Finishing theorem proven. In a beam search it saves 8 to 10% of the work and almost never wins an extra deal. `docs/h5_finishing_theorem.md`.

**Archive variants, 60 s per deal on the 72 open deals.** Filing by rank pattern: 4 wins. By suits, by hidden cards and key cards, coarse, any of the four, or rank pattern with a bias to advanced positions: none. Longer second pass of the first, 120 s: none.

**Memory limit reached.** Side jobs filled the 24 GiB project limit and the kernel stopped several of them; the replication was not affected. Side jobs now have their own lower limit.

**Archive with the support rule as a filter** (`tools/archive4.cpp`), 120 s per deal on 68 open deals: 1 win, 534804. All archive passes of this phase, by nominal time:

| Pass | CPU hours | Wins | Wins per CPU hour |
|---|---:|---:|---:|
| Rank pattern, 60 s, 72 deals | 1.2 | 4 | 3.3 |
| Five other measures, 60 s, 72 deals each | 6.0 | 0 | 0 |
| Rank pattern, 120 s, 68 deals | 2.3 | 0 | 0 |
| Rank pattern with filter, 120 s, 68 deals | 2.3 | 1 | 0.4 |

Returns are falling. The next method starts GPU beams from archive positions.

**Replication finished.** 999,844 won, 3 proven lost, 153 unknown in 2.70 h, all wins replayed in Python. No difference from the primary study in any of the seven comparisons written down beforehand (smallest unadjusted p 0.12). `reports/replication-main/`.

**Milestone counts: the older table was right to show more.** A review found 69/46/45 deals with a first empty column, two empty and a run in the older table against 61/15/12 in the matrix. The older runs stored counts without moves, and I had not compared the two tables. The searches stop on the clock, so a repeat on a busy machine falls short;
stopped by recorded positions and beams instead, every repeat finished so far matches its stored note in all six numbers. `reports/open72/recovery/`.

**Eleven more open deals won** by GPU beams from archive positions (999,936 won, 56 open). `reports/open72/README.md`.

**A wrong comment caught before use.** The support rule proves "cannot be won", not "no event possible". The first version of `tools/firstevent.cpp` treated them as one; it now counts them apart.

**Memory limit hit by my own test.** A side run on deal 266265 pushed the total to 24 GiB and the kernel stopped the proof run on 300092, which was started again. Partial output was discarded.

**A bug in my own tools hid wins.** Searches started after a completed run could not report a win. Frozen studies and all loss proofs are unaffected. Repaired, with a permanent card-count invariant and restart tests. `reports/completed-run-bug/`.

**Fifteen more open deals won** (999,951 won, 41 open), most of them by GPU beams from positions along milestone lines. Both exact three-empty positions of 275127 and 135347 are winnable.

**Stronger finishing theorem**: strictly descending columns and one empty column suffice; a corollary covers inversions when there are several empty columns. `docs/descending_theorem.md`.

**Correction:** the commit message "six more open deals won" should say five.

**Gap in the written proof of the descending theorem, found by a reviewer.** The text allowed a run to complete only at the last step. It can complete at any step, also in the middle of an exchange. Lemma R now covers this in every step; the statement and the program are unchanged. The older finishing theorem had the same gap and is corrected too.

**Corollary with gaps** (Corollary 2, `docs/descending_theorem.md`). It covers about one more search position in a hundred than Corollary 1, and only 5 of 551,779 and 2 of 1,729,272 positions that the old greedy program did not finish. A mathematical result, not a better solver.

**Per-card invariant:** tableau + stock + completed runs of the suit = 2 for every card. `reports/completed-run-bug/README.md`.

**300092 is lost**, by two programs: no column can be emptied and no run completed. **Eleven more open deals won** by GPU beams from milestone lines: 999,962 won, 9 lost, 29 unknown.

**First exploratory work on the replication's 153 open deals:** 21 won (GPU beams from milestone lines again), 3 proven lost (188191, 280257, 988922), 129 unknown. `reports/replication-open/`. The frozen replication result does not change.

**Repaired archive search on the open primary deals:** 41 deals, no win; 557 new GPU starts from its lines, no win. The method is exhausted there for now.

**266265 is lost, and the proof is short.** The only open primary deal without a line to an empty column cannot have one. While reading its layout I took a face-down card for a face-up one and "found" a four-move win of a column; the exact listings disagreed, and they were right. The same slip was built into my rules: they let face-down cards leave a column together.
Corrected, the structural rule condemns 266265 at once (`docs/proofs.md`, order rule). Of two million first positions it adds exactly this one.

**Replication, exploratory:** the repaired archive search won 57 of 129 open deals and GPU beams from its lines 14 more: 999,936 won, 6 lost, 58 unknown.

**Many of the best stored lines were dead ends, provably.** With the order rule the support certificate condemns the last part of almost every milestone line of the open primary deals: 363814 is lost from move 25 of its first-column line and from move 68 of its two-run line. None of 16,917 positions on 93 hard winning lines is condemned.

**990676 is lost, although a column can be emptied.** Listing all play through events, with that certificate as the only pruning, took 87,427 positions. A second program in C, written from the deck and the written rules only, agrees.

**A slip of mine:** I reported that the order rule brought nothing new to the listings. The program had failed to compile and the old one had run.

**Three more replication deals won** after dropping the provably dead starting positions: 999,939 won, 55 unknown.

**A billion deals with the order rule:** 3,338 lost from the first position alone, against 2,643 without it, on the same deals. `reports/order-screen/`.

**363814: empty columns against runs.** No set of weights changed the outcome; the position at the fourth stock row decides. `reports/open72/README.md`.

**Third slip of the day, a crash:** since the completed-run repair, `archivew` counted runs twice when filing a line and could write outside an array. Found in a comparison run, repaired; published results stand (`reports/completed-run-bug/README.md`).

**Rank sets of blocking certificates** (question of a reviewer): exactly 596 of 609 sets occur, seven ranks are possible, six non-king ranks can be necessary. The three exceptional deals of the billion screen do not need their extra ranks.

**Error in a published theorem, found and corrected.** The blocking-set theorem of `docs/blocking_sets.md` was false as stated: its definition of cards that leave together used neighbouring pile cards, but a free card between two locked ones may be gone before the next row is dealt. Found while proving that certificates and the order rule are equivalent; small games listed completely give thousands of counterexamples. The order rule had it right from the start, and every published loss rests on it or on listings, so **no deal changes its class**. All 3,338 screen losses have a certificate in the corrected sense; 82 shortened ones had been invalid. The earlier tests could not see it: they compared the two on losses, where both agree, and on random deals, where neither applies. Altered losses are now used as well (16,000, no difference; the old definition fails on 16 of them).

**Theory page** (`docs/blocking_theory.md`): realization theorem for generalized Spider with 596 as a special case, certificates as a join-semilattice, equivalence with the order rule, exact probability of locks with one temporary rank, and from these a purely mathematical lower bound: a random deal is lost with probability at least 1.0365 in a million. The idea of blocking sets is known from work on Klondike (de Ruiter 2012; Dang and others 2024).

**Early starts at equal cost** (60 s on one thread, width 4,000 chosen on other deals): 59 of 73 fresh hard deals and 13 of the 42 hardest solved primary deals; archive 68 and 3, quality-diversity 67 and 13, beam 39 and 0. Six of the 42 were won by early starts only.

**Exploratory wins:** 794345 (quality-diversity, second seed); 301926, 793619, 948832 (backtracking alternatives).

**Choosing the starts of beams** (`reports/early-starts/`): among 115 hard deals 200 best-rated starts win 76, random ones 86, worst-rated 62. No mixture beats random starts alone, against my own first guess. The best-rated positions crowd together; their beams still visit different positions, but share their fate. Rows 2 and 3 are the best places to start; one beam of width a million wins as many ordinary hard deals at the same cost. A validation on fresh deals with a published protocol is running.

**Five more open deals won** by early starts (2894, 305276, 830926; 704658, 996642): 46 of 2,000,000 deals are left. Six of the eight rounds of early starts won nothing: this method, too, is running dry.

**Third seed of the quality-diversity search on the 51 deals then open: no win** (seed 1: 10 of 82, seed 2: 8 of 72). The method is not run on them again with these settings.

**Proof-guided backtracking pays off after all:** the remaining alternatives (32,045 starts, 563 GPU seconds) won four more open deals, 150631, 230614, 561690, 885494; seven in total. 42 deals are left.

## 2026-12-27, evening: two more losses, components, decisive mistakes

- **94195 and 251408 are proved lost** (complete listing; `certify/winless.c`, 64 of 64 parts each). Combined exploratory: 1,999,940 won, 20 lost, 40 open. The bound is unchanged: it counts wins.
- 251408 fell in 53 s once positions were tested one stock row earlier with 20,000 instead of 1,000 abstract states per test. A sweep of all open deals with that setting is running.
- Five deals had no backtracking alternatives because lines were stored only at a first emptied column or completed run, and no CPU search recorded either on them. `tools/deeplines` stores the deepest lines anyway.
- Moves that can be undone never decide a deal; undoable moves give the strongly connected components exactly (`docs/no_return.md`).
- 8,240 + 616 decisive mistakes with two independent proofs of loss (`reports/no-return/`). One failed line of an open-then-won deal closed to a single move (384704, positions 115 and 116); the other intervals stay wide.
- **Correction of a preliminary figure:** the odds ratio for filling an empty column was first computed from repeated rows (about 200). Counted once per segment with equal weight per deal it is 5.1 (3.9 to 6.5). The completed runs that lose come from seven deals, not eight.
- Failed lines of deals won later: 210 of 886 have a win at one end and a proof of loss at the other, median 37 unknown positions between them; one closed to a single move.
- Exits of a component: one per arrangement for a stock row, few classes for all other moves (theorems 5 to 7). Whether an exit can happen still needs the inside of the component.
- Move penalties in the beam (width 250, 3,000 development deals, 2,700 solved without): from 2,463 (strong penalty for filling a column) to 2,714 (mixed suits, 103 against 89, not significant). One prospective check is running.
- `packages/spark`: complete listings on a 64 GiB budget, rehearsed on x86-64 with controls, stop, restart, damaged checkpoints and second proofs. Not tried here: ARM64, GCC 11.5, real Screen.
- Prospective check of the mixed-suit penalty: 8,975 against 8,978 of 10,000 (p = 0.94). No simple penalty helps; the solver is unchanged.
- Validation of start selection (300 fresh hard deals): primary comparison null (277 against 275, p = 0.79); best-rated starts and crowded starts cover fewer deals (258 and 238; both confirmed after correction); mixtures give nothing.
- Wide backtracking (width 64,000 from 7,019 alternatives): 79838, 323993, 637769, 820409 won. Combined exploratory: 1,999,944 won, 20 lost, 36 open, bound 99.99650%.
- All remaining alternatives at width 64,000 (18,559): 363814, 167936, 885840 won. Combined exploratory: 1,999,947 won, 20 lost, 33 open.
- Random early starts at width 64,000 (23,764): 405875, 288734, 942307 won. Combined exploratory: 1,999,950 won, 20 lost, 30 open, bound 99.99683%.
- tools/firstevent: long stages can be done in chunks (KEEP, MAXSTAGE, START of any stage). Check on 251408: 168 + 36,602 + 36,195 + 34,495 = 107,460 positions, the same as in one run; a cut file is refused; pieces print LOST-STARTS, never LOST. Sampled listing costs of the open deals: tools/listing_cost.py.
- Random early starts at width 64,000 (70,900): 34630, 360116, 485151, 572506, 784857, 90487 won. Combined exploratory: 1,999,956 won, 20 lost, 24 open, bound 99.99717%.
