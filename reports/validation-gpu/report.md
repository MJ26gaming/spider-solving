# Experiment `validation-gpu`

Dataset `validation`, 10000 of 10000 deals attempted, state `finished`. Ruleset `spider4-strict-v1`, generator `sha256ctr-fy-v1`.
Solver `gpubeam` at commit `01e77109e8f6`, build `GNU-16.2.1 Release native=ON`.

| Outcome | Deals | Proportion |
|---|---:|---:|
| Verified solved | 9999 | 99.9900% |
| Proven unwinnable | 0 | 0.0000% |
| Unknown | 1 | 0.0100% |

- Winnability, exact one-sided 95% lower bound (unknowns counted as losses): **99.9526%**
- Winnability, exact one-sided 95% upper bound (from proven losses only): **100.0000%**
- Unknown deals are unresolved, not unwinnable.

## Solve rate by budget

| Beam width | Attempted | Solved at this stage | Cumulative solved | Rate |
|---:|---:|---:|---:|---:|
| 200 | 10000 | 8815 | 8815 | 88.1500% |
| 2000 | 1185 | 1051 | 9866 | 98.6600% |
| 16384 | 134 | 124 | 9990 | 99.9000% |
| 131072 | 10 | 6 | 9996 | 99.9600% |
| 1000000 | 4 | 3 | 9999 | 99.9900% |

## Cost

| Measure | Value |
|---|---:|
| GPU wall time (h) | 0.026 |
| Solutions per GPU hour | 381,571 |
| Median solution length (moves) | 178 |

## Unresolved deals

1832

![Solve rate and solution length](curves.png)
