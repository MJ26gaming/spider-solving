# Primary study and replication

Same program, binaries, widths and settings (enforced by hash); different deals, both fixed in advance.

| | Primary | Replication | Pooled |
|---|---:|---:|---:|
| Deals | 1,000,000 | 1,000,000 | 2,000,000 |
| Verified winning | 999,831 | 999,844 | 1,999,675 |
| Proven unwinnable (rules declared at the freeze) | 3 | 3 | 6 |
| Unknown | 166 | 153 | 319 |
| One-sided 95% lower bound | 99.98080% | 99.98218% | 99.98219% |
| One-sided 99% lower bound | 99.97982% | 99.98124% | 99.98153% |
| One-sided 95% upper bound | 99.99992% | 99.99992% | 99.99987% |
| Simultaneous 95% interval, lower | 99.98035% | 99.98175% | 99.98188% |
| Simultaneous 95% interval, upper | 99.99994% | 99.99994% | 99.99989% |

Pooling is appropriate here: both samples are independent, of fixed size, from the same generator and judged by the same fixed method, so together they are one sample of two million. The replication alone is the cleaner evidence, since its deals were untouched by any development.

## Do the two agree?

| Quantity | Primary | Replication | Fisher p | Holm-adjusted p |
|---|---:|---:|---:|---:|
| won by the frozen run | 999,831 of 1,000,000 (99.9831%) | 999,844 of 1,000,000 (99.9844%) | 0.506 | 1.000 |
| won at width 200, of those tried | 885,008 of 1,000,000 (88.5008%) | 884,889 of 1,000,000 (88.4889%) | 0.794 | 1.000 |
| won at width 2,000, of those tried | 103,280 of 114,992 (89.8149%) | 103,298 of 115,111 (89.7377%) | 0.545 | 1.000 |
| won at width 16,384, of those tried | 9,853 of 11,712 (84.1274%) | 10,025 of 11,813 (84.8641%) | 0.121 | 0.849 |
| won at width 131,072, of those tried | 1,455 of 1,859 (78.2679%) | 1,385 of 1,788 (77.4609%) | 0.576 | 1.000 |
| won at width 1,000,000, of those tried | 235 of 404 (58.1683%) | 247 of 403 (61.2903%) | 0.389 | 1.000 |
| structural losses | 3 of 1,000,000 (0.0003%) | 3 of 1,000,000 (0.0003%) | 1.000 | 1.000 |
| solution length, largest gap between distributions | | 0.00101 | 0.686 | not in the family |

| Width | GPU s per extra win, primary | replication |
|---:|---:|---:|
| 200 | 0.003563 | 0.003641 |
| 2,000 | 0.01957 | 0.01975 |
| 16,384 | 0.1303 | 0.1298 |
| 131,072 | 0.9015 | 0.9102 |
| 1,000,000 | 6.975 | 6.707 |

GPU times are not a controlled comparison: other analysis work ran on the CPU beside both studies.

A large p-value is not proof that the rates are equal; it says a difference of this size is ordinary for two samples of a million.
Difference in the share won: -13 per million, 95% interval -48 to +22 (normal approximation).
