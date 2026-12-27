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

Freeze procedure:

1. choose solver arguments and budgets on `dev`, check once on `validation`;
2. commit; write `configs/frozen_methodology.json` with `budgets`, `solver_args`, `git_commit` (the file itself stays uncommitted or
   is committed separately so that the recorded commit matches `git describe`);
3. the runner refuses `research` and `replication` unless the configuration matches the file;
4. fix `n` in advance. If the run stops early, report the bound for the prefix actually attempted and say so;
5. later work on unresolved held-out deals is reported separately as exploratory. New wins may raise the verified count, but
   any solver tuned on those deals must not be scored on them.
