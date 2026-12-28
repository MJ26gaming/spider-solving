# Protocol: which 200 starts? Validation on fresh deals

Fixed on 2026-12-27, before any deal of the stream below was generated or searched. The exploratory results that led to it are in `mixture.md` and `diversity.md`.

**Deals.** Generator `sha256ctr-fy-v1`, new stream `mix-val`, indices 0 to 199,999. *Hard* = missed by GPU beams of width 1,000, then 4,000, then 16,000. The first 300 hard deals in index order are used, or all if there are fewer.

**Arms.** Each arm gives every deal up to 200 starts right after stock row 3, one beam of width 8,000 per start. Listing cap 200,000 positions, seed 1, so all arms choose from the same positions (`tools/earlysplit 3 200 200000 1 400 PICK LAMBDA`).

| Arm | PICK, LAMBDA | Starts |
|---|---|---|
| R | 0 | random |
| B | 1 | best-rated |
| D | 3, 2 | one after another the greatest q + 2d: q = share of positions rated lower, d = distance from the nearest start chosen |
| V | 3, -1 | distance alone |
| T | 4 | random among the best-rated tenth |
| N | 5 | one random position and those nearest to it |

LAMBDA = 2 was taken from a flat exploratory table (`diversity.md`); it is not claimed to be best.

**Outcome.** Deal won by at least one start; every win replayed.

**Primary comparison.** D against R, exact two-sided McNemar test, level 0.05.

**Secondary**, Holm-corrected together:
1. B against R: does the coverage loss of the best-rated repeat?
2. T against B: does the evaluation work when the starts are spread out?
3. N against R: does crowding alone cost coverage, without any evaluation?
4. V against D: does the evaluation add anything to distance?

**Mixtures**, computed from arms B and R without new beams: expected deals won with b = 12 and b = 20 best-rated and 200 - b random starts, difference to R with a paired bootstrap interval over deals. b = 12 was the exploratory optimum on the 42 resistant deals and b = 0 the one on all deals, so the prediction is **no gain**.

**Also recorded.** GPU seconds of every beam; all results again at equal GPU time; one beam of width 128,000 per deal, to split the deals into those it wins and those it misses.

No arm, deal or start is left out afterwards. Deals of this stream are not used for tuning before the analysis is finished.
