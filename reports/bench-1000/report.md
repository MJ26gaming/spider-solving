# Experiment `bench-1000`

Dataset `dev`, 1000 of 1000 deals attempted, state `finished`. Ruleset `spider4-strict-v1`, generator `sha256ctr-fy-v1`.
Solver `--algo portfolio` at commit `20b51aeeee48`, build `GNU-16.2.1 Release native=ON`.

| Outcome | Deals | Proportion |
|---|---:|---:|
| Verified solved | 1000 | 100.0000% |
| Proven unwinnable | 0 | 0.0000% |
| Unknown | 0 | 0.0000% |

- Winnability, exact one-sided 95% lower bound (unknowns counted as losses): **99.7009%**
- Winnability, exact one-sided 95% upper bound (from proven losses only): **100.0000%**
- Unknown deals are unresolved, not unwinnable.

## Solve rate by budget

| Budget (s) | Attempted | Solved at this stage | Cumulative solved | Rate |
|---:|---:|---:|---:|---:|
| 0.1 | 1000 | 870 | 870 | 87.0000% |
| 1.0 | 130 | 122 | 992 | 99.2000% |
| 10.0 | 8 | 6 | 998 | 99.8000% |
| 60.0 | 2 | 2 | 1000 | 100.0000% |

## Cost

| Measure | Value |
|---|---:|
| Solve time P50 (s, all stages, unknowns censored) | 0.013 |
| Solve time P90 (s, all stages, unknowns censored) | 0.272 |
| Solve time P95 (s, all stages, unknowns censored) | 0.301 |
| Solve time P99 (s, all stages, unknowns censored) | 0.948 |
| Solve time P99.9 (s, all stages, unknowns censored) | 22.924 |
| Nodes expanded per CPU second | 682,962 |
| Median nodes per solution | 7,684 |
| Median solution length (moves) | 174 |
| Largest search memory (MiB) | 171 |
| Total solver CPU (h) | 0.040 |
| Solutions per CPU hour | 25,102 |
| Solutions per kWh | not measured (RAPL counters need root) |

## Unresolved deals

none

![Solve rate and solution length](curves.png)
