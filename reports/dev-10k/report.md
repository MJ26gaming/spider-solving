# Experiment `dev-10k`

Dataset `dev`, 10000 of 10000 deals attempted, state `finished`. Ruleset `spider4-strict-v1`, generator `sha256ctr-fy-v1`.
Solver `--algo portfolio` at commit `20b51aeeee48`, build `GNU-16.2.1 Release native=ON`.

| Outcome | Deals | Proportion |
|---|---:|---:|
| Verified solved | 9996 | 99.9600% |
| Proven unwinnable | 0 | 0.0000% |
| Unknown | 4 | 0.0400% |

- Winnability, exact one-sided 95% lower bound (unknowns counted as losses): **99.9085%**
- Winnability, exact one-sided 95% upper bound (from proven losses only): **100.0000%**
- Unknown deals are unresolved, not unwinnable.

## Solve rate by budget

| Budget (s) | Attempted | Solved at this stage | Cumulative solved | Rate |
|---:|---:|---:|---:|---:|
| 0.1 | 10000 | 8600 | 8600 | 86.0000% |
| 1.0 | 1400 | 1313 | 9913 | 99.1300% |
| 10.0 | 87 | 59 | 9972 | 99.7200% |
| 60.0 | 28 | 18 | 9990 | 99.9000% |
| 600.0 | 10 | 6 | 9996 | 99.9600% |

## Cost

| Measure | Value |
|---|---:|
| Solve time P50 (s, all stages, unknowns censored) | 0.011 |
| Solve time P90 (s, all stages, unknowns censored) | 0.275 |
| Solve time P95 (s, all stages, unknowns censored) | 0.302 |
| Solve time P99 (s, all stages, unknowns censored) | 0.960 |
| Solve time P99.9 (s, all stages, unknowns censored) | 66.242 |
| Nodes expanded per CPU second | 572,139 |
| Median nodes per solution | 7,501 |
| Median solution length (moves) | 174 |
| Largest search memory (MiB) | 1368 |
| Total solver CPU (h) | 1.455 |
| Solutions per CPU hour | 6,868 |
| Solutions per kWh | not measured (RAPL counters need root) |

## Unresolved deals

2309, 2464, 7539, 9128

![Solve rate and solution length](curves.png)
