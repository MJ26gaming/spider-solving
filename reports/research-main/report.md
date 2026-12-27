# Primary study `research-main`

1,000,000 of 1,000,000 deals of dataset `research`, commit `337a71368601`, state `finished`.

| Outcome | Deals | Share |
|---|---:|---:|
| Verified winning | 999,831 | 99.9831% |
| Proven unwinnable | 3 | 0.0003% |
| Unknown | 166 | 0.0166% |

| Bound on winnability (exact Clopper-Pearson) | Value |
|---|---:|
| One-sided 95% lower (unknowns counted as losses) | 99.98080% |
| One-sided 99% lower | 99.97982% |
| One-sided 95% upper (proven losses only) | 99.99992% |
| Simultaneous 95% interval (97.5% each side) | 99.98035% to 99.99994% |

## Beam widths

| Width | Attempted | Won | Win rate of those left | Cumulative | GPU hours | GPU s per extra win | Batches' notes (deals) |
|---:|---:|---:|---:|---:|---:|---:|---|
| 200 | 1,000,000 | 885,008 | 88.50% | 88.5008% | 0.876 | 0.003563 | crowded table 1,000,000 |
| 2,000 | 114,992 | 103,280 | 89.81% | 98.8288% | 0.561 | 0.01957 | crowded table 114,992 |
| 16,384 | 11,712 | 9,853 | 84.13% | 99.8141% | 0.356 | 0.1303 | crowded table 11,712 |
| 131,072 | 1,859 | 1,455 | 78.27% | 99.9596% | 0.364 | 0.9015 | crowded table 1,859 |
| 1,000,000 | 404 | 235 | 58.17% | 99.9831% | 0.455 | 6.975 | crowded table 312 |

## Resources

| Measure | Value |
|---|---:|
| Wall time | 2.65 h in 1 session(s) |
| Deals per second, overall | 105 |
| GPU busy, mean | 99% |
| CPU busy, mean (whole machine, includes my parallel analysis work) | 11% |
| VRAM in use, peak (whole GPU) | 10.3 GiB |
| Solver host memory, peak | 0.16 GiB |
| System memory in use, peak | 26.2 GiB |
| Database growth | 1.26 GiB |
| GPU board energy (power sensor, 5 s samples) | 0.70 kWh, mean 263 W |
| CPU and system energy | not measured |
| Verified wins per GPU kWh | 1,437,119 |

Solution length, not minimised: median 178, 1% to 99% 144 to 224, range 117 to 290 moves.

![Unresolved deals, marginal cost, solution length](figures.png)

All 169 unresolved deals with decks and classification: `unresolved.csv`.
