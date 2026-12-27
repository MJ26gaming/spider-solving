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
