# Statistical methodology (draft, not frozen)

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

Proposed primary configuration (checked once on `validation`, 2026-12-26): GPU beam, default weights, widths
200, 2000, 16384, 131072, 1000000, n = 1,000,000. Beam results vary slightly between runs because ties are broken by arrival
order; every counted win is verified, so this affects efficiency, not validity.

Freeze procedure:

1. choose solver arguments and budgets on `dev`, check once on `validation` (done for the proposal above);
2. commit, rebuild, then run `spiderlab freeze`. It records widths or budgets, arguments, n and the git tree hashes of `core`, `gpu` and `apps`;
3. the runner refuses `research` and `replication` unless all of these match;
4. n is fixed in advance. If a run stops early, report the bound for the prefix actually attempted and say so;
5. run both held-out datasets before looking for improvements. Later work on unresolved held-out deals is reported separately as
   exploratory: new wins may raise the verified count, but a solver tuned on those deals must not be scored on them.
