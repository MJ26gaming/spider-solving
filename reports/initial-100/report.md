# Experiment `initial-100`

Dataset `dev`, 100 of 100 deals attempted, state `finished`. Ruleset `spider4-strict-v1`, generator `sha256ctr-fy-v1`.
Solver `--algo portfolio` at commit `c00d2516f8bb-dirty`, build `GNU-16.2.1 Release native=ON`.

| Outcome | Deals | Proportion |
|---|---:|---:|
| Verified solved | 100 | 100.0000% |
| Proven unwinnable | 0 | 0.0000% |
| Unknown | 0 | 0.0000% |

- Winnability, exact one-sided 95% lower bound (unknowns counted as losses): **97.0487%**
- Winnability, exact one-sided 95% upper bound (from proven losses only): **100.0000%**
- Unknown deals are unresolved, not unwinnable.

## Solve rate by budget

| Budget (s) | Attempted | Solved at this stage | Cumulative solved | Rate |
|---:|---:|---:|---:|---:|
| 0.1 | 100 | 57 | 57 | 57.0000% |
| 1.0 | 43 | 34 | 91 | 91.0000% |
| 10.0 | 9 | 9 | 100 | 100.0000% |
| 60.0 | 0 | 0 | 100 | 100.0000% |

## Cost

| Measure | Value |
|---|---:|
| Solve time P50 (s, all stages, unknowns censored) | 0.083 |
| Solve time P90 (s, all stages, unknowns censored) | 0.914 |
| Solve time P95 (s, all stages, unknowns censored) | 2.417 |
| Solve time P99 (s, all stages, unknowns censored) | 5.576 |
| Solve time P99.9 (s, all stages, unknowns censored) | 6.310 |
| Nodes expanded per CPU second | 542,098 |
| Median nodes per solution | 36,778 |
| Median solution length (moves) | 181 |
| Largest search memory (MiB) | 61 |
| Total solver CPU (h) | 0.014 |
| Solutions per CPU hour | 7,119 |
| Solutions per kWh | not measured (RAPL counters need root) |

## Unresolved deals

none

![Solve rate and solution length](curves.png)
