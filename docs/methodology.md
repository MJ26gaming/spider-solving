# Statistical methodology (frozen 2026-12-27; the primary study is complete)

Population: uniformly random orderings of two standard decks, ruleset `spider4-strict-v1`, perfect information.

| Dataset | Size | Use |
|---|---:|---|
| `dev` | 10,000 | engineering benchmarks, budget choice, reports |
| `train` | 100,000 | weight tuning, machine learning |
| `validation` | 10,000 | one check of a chosen configuration |
| `explore` | unlimited | searching for unwinnable deals; never used for winnability estimates of the main study |
| `research` | 1,000,000 | primary estimate, untouched until freeze |
| `replication` | 1,000,000 | replication, untouched until freeze |

Primary quantity: `p`, the probability that a random deal is winnable. With `n` deals fixed in advance, `k` verified wins and
`l` proven losses:

- lower bound: exact one-sided 95% Clopper-Pearson bound for `k` successes in `n` (all unresolved deals count as losses);
- upper bound: exact one-sided 95% Clopper-Pearson upper bound for `n - l` successes in `n` (all unresolved deals count as wins);
- together they form an interval with at least 90% coverage. Use 97.5% one-sided bounds for a 95% interval.

Both are valid however deals fail, because verification makes `k` and `l` undercounts. No extrapolation of failure rates is used.
Solve-time quantiles treat unresolved deals as right-censored; a quantile that falls in the censored part is reported as undetermined.

## Primary study, declared before the first research deal was generated

- **Configuration:** GPU beam, default weights, `--fanout 40`, widths 200, 2000, 16384, 131072, 1000000, batch of 1,000,000 states, `research` deals 0 to 999,999.
- **Win:** a line accepted by the C++ verifier before storage and by the Python checker afterwards, on a deck regenerated from its index.
- **Loss:** a deal left unresolved by the solver and condemned by the structural or capacity (2,000 states) rule as of the freeze.
- **Everything else is unknown.** Rates by width describe this solver only.
- **Bounds:** exact Clopper-Pearson. One-sided 95% and 99% lower bounds count unknowns as losses. The one-sided upper bound uses proven losses only.
  The simultaneous 95% interval joins a 97.5% lower bound from wins with a 97.5% upper bound from losses (Bonferroni, so coverage is at least 95%).
- **Later work** on unresolved deals is stored as `exploratory` and reported in separate rows. Its bounds stay valid for winnability, because classification
  of a fixed sample by any sound method leaves the sample unselected; it says nothing about solver performance.

Freeze procedure:

1. choose solver arguments and budgets on `dev`, check once on `validation` (done for the proposal above);
2. commit, rebuild, then run `spiderlab freeze`. It records widths or budgets, arguments, n and the git tree hashes of `core`, `gpu` and `apps`;
3. the runner refuses `research` and `replication` unless all of these match;
4. n is fixed in advance. If a run stops early, report the bound for the prefix actually attempted and say so;
5. run both held-out datasets before looking for improvements. Later work on unresolved held-out deals is reported separately as
   exploratory: new wins may raise the verified count, but a solver tuned on those deals must not be scored on them.

## Departures and clarifications

- Step 5 above said both held-out datasets would run before any improvement. On instruction, replication waits, so improvements were developed first. They live on branch `phase3`;
  the frozen program is unchanged and its hashes are still enforced, so the replication remains a test of the same method.
- `spider scan --capacity N` runs the capacity rule instead of the structural rule, not in addition. The declared analysis needs both, so they were run separately: structural 3 losses, capacity (2,000 states) none.
- The replication has since run with the frozen program. The comparison program `python/spiderlab/replicate.py` was committed before its result was known.
