# Frozen study `replication-main`

1,000,000 of 1,000,000 deals of dataset `replication`, commit `c32dbcf0f6b1`, state `finished`.

| Outcome | Deals | Share |
|---|---:|---:|
| Verified winning | 999,844 | 99.9844% |
| Proven unwinnable | 3 | 0.0003% |
| Unknown | 153 | 0.0153% |

| Bound on winnability (exact Clopper-Pearson) | Value |
|---|---:|
| One-sided 95% lower (unknowns counted as losses) | 99.98218% |
| One-sided 99% lower | 99.98124% |
| One-sided 95% upper (proven losses only) | 99.99992% |
| Simultaneous 95% interval (97.5% each side) | 99.98175% to 99.99994% |

## Beam widths

| Width | Attempted | Won | Win rate of those left | Cumulative | GPU hours | GPU s per extra win | Batches' notes (deals) |
|---:|---:|---:|---:|---:|---:|---:|---|
| 200 | 1,000,000 | 884,889 | 88.49% | 88.4889% | 0.895 | 0.003641 | crowded table 1,000,000 |
| 2,000 | 115,111 | 103,298 | 89.74% | 98.8187% | 0.567 | 0.01975 | crowded table 115,111 |
| 16,384 | 11,813 | 10,025 | 84.86% | 99.8212% | 0.362 | 0.1298 | crowded table 11,813 |
| 131,072 | 1,788 | 1,385 | 77.46% | 99.9597% | 0.350 | 0.9102 | crowded table 1,788 |
| 1,000,000 | 403 | 247 | 61.29% | 99.9844% | 0.460 | 6.707 | crowded table 313 |

## Resources

| Measure | Value |
|---|---:|
| Wall time | 2.70 h in 1 session(s) |
| Deals per second, overall | 103 |
| GPU busy, mean | 98% |
| Memory allocated by all project processes together, peak (kernel accounting, includes analysis work beside the run) | 22.3 GiB |
| The same with file cache, peak; hard limit 24 GiB | 22.5 GiB |
| Processes stopped by the limit | 7 |
| VRAM in use, peak (whole GPU) | 9.9 GiB |
| GPU board energy (power sensor samples) | 0.70 kWh, mean 259 W |
| CPU and system energy | not measured |
| Verified wins per GPU kWh | 1,432,238 |

The processes stopped by the memory limit were analysis jobs running beside the study. The study itself was not interrupted.

Solution length, not minimised: median 178, 1% to 99% 144 to 224, range 123 to 283 moves.

![Unresolved deals, marginal cost, solution length](figures.png)

All 156 unresolved deals with decks and classification: `unresolved.csv`.
