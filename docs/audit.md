# Pre-freeze audit, 2026-12-26

Done before any research deal was generated. Raw output: `audit/results_reduced.md`, `audit/results_shuffle.md`.

| Item | Finding | Evidence |
|---|---|---|
| Shuffle uniform | no deviation found | chi-square on 2M decks; two borderline values (p = 0.080, 0.061) were repeated once on 8M new decks: p = 0.70, 0.62 |
| Shuffle reproducible | yes | the Python reimplementation regenerates the deck of every stored win (31,375) |
| Datasets independent, no leakage | yes, by construction | name and index are hashed into every random block; weights used `train`, configuration used `dev`, `validation` was run once; the database holds no research or replication deal |
| Spider rules, run removal, stock order | agree with external games | 40,508 plspider wins replay, apart from the documented difference in run removal; unit tests |
| Verification independent | C++ verifier is separate from the engine; Python checker shares no code with either | 600 corrupted lines: same verdict on all, 596 rejected (the other 4 are still valid wins) |
| Confidence bounds | correct | match SciPy's beta quantiles to 2e-8 relative |
| Kill, crash, terminate, pause, resume | no lost or duplicated attempts | runner and solver killed with SIGKILL, then SIGTERM and pause |
| GPU nondeterminism | affects which deals a width solves, not validity | width 200, 5,000 deals, three runs: 4410, 4423, 4415 solved; 4,278 in all runs, 4,547 in at least one; no solution text identical in the first two |

## Defects found and corrected

1. **Freeze was incomplete.** It did not cover the start index, batch size, runner, verifier, statistics code or the binaries, and it was not checked again on resume. It
   now records all of these plus the toolchain, and is checked at creation and at every resume.
2. **GPU overflows were only summed on stderr.** Candidate, frontier and pool overflow, score clamping, crowded hash tables and a full node log are now
   counted separately and stored in the `note` of every attempt in the affected batch. Allocation failure ends the process; its batch is redone.
3. **Candidate overflow at width 1,000,000.** Up to 14.7M children were dropped in arrival order rather than by score. Verdicts were unaffected (a miss is UNKNOWN),
   but the stage was not a faithful beam. `--fanout 40` removes it on the six dev deals that reach this width, with the same outcomes.
   The validation run was done before this correction.
4. Remaining known imperfection: `crowded_table` notes mean that some duplicate states were kept. That costs efficiency only.

## Impossibility rules

- **Mathematical argument:** `docs/proofs.md`. Not machine-checked.
- **Empirical validation:** 13,923 small games were decided completely (5,491 winnable) and every one of their 63.8M positions checked: 9.4M were condemned, none wrongly.
  With larger limits, 18 further five-column games (13 winnable) added 14.7M positions, none wrong.
  No position on 20,279 full-size winning lines (3.6M positions) is condemned.
- **Not validated:** 8,585 of 22,508 games in the first run and 115 of 133 in the second exceeded the size limit and were excluded. Exclusion is not random:
  large graphs belong mostly to winnable games, and five-column shapes are thinly covered. Nothing larger than 5 columns by 5 ranks, or 4 columns by 7 ranks, was checked exhaustively.
- **Mutation test:** 10 of 10 deliberately unsound variants were caught by the same test. Three further variants are equivalent for a reason
  written in `audit/mutate.py`, and pass as they should.
- **Certificates:** the set M of the structural rule is recomputed by an independent Python program. The capacity rule has no independent checker yet.
