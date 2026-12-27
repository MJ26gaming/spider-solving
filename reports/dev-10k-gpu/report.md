# Experiment `dev-10k-gpu`

Dataset `dev`, 10000 of 10000 deals attempted, state `finished`. Ruleset `spider4-strict-v1`, generator `sha256ctr-fy-v1`.
Solver `gpubeam` at commit `20b51aeeee48`, build `GNU-16.2.1 Release native=ON`.

| Outcome | Deals | Proportion |
|---|---:|---:|
| Verified solved | 9993 | 99.9300% |
| Proven unwinnable | 0 | 0.0000% |
| Unknown | 7 | 0.0700% |

- Winnability, exact one-sided 95% lower bound (unknowns counted as losses): **99.8686%**
- Winnability, exact one-sided 95% upper bound (from proven losses only): **100.0000%**
- Unknown deals are unresolved, not unwinnable.

## Solve rate by budget

| Beam width | Attempted | Solved at this stage | Cumulative solved | Rate |
|---:|---:|---:|---:|---:|
| 200 | 10000 | 8873 | 8873 | 88.7300% |
| 2000 | 1127 | 1007 | 9880 | 98.8000% |
| 16384 | 120 | 104 | 9984 | 99.8400% |
| 131072 | 16 | 9 | 9993 | 99.9300% |

## Cost

| Measure | Value |
|---|---:|
| GPU wall time (h) | 0.022 |
| Solutions per GPU hour | 454,084 |
| Median solution length (moves) | 178 |

## Unresolved deals

2309, 2368, 2464, 6697, 7322, 7539, 9128

![Solve rate and solution length](curves.png)
