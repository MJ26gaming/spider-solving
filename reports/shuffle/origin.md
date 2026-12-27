# Does the plspider shuffle produce too many lost deals?

**No sign of it.** plspider's 32,000 games come from one simple generator family and include two provably lost deals, where 0.08 were expected. Over 300 million seeds of that family against 300 million uniform deals
the rates agree: ratio 1.05, 95% interval 0.95 to 1.16. Losses are also spread over the seeds as chance would spread them.

The probability of two or more losses in one given block of 32,000 is 0.3%. That number was looked at only because the block was already known to hold two, so it must not be read as a test result.
The low seeds (first million: 8 against 2.6) share that problem, since they contain the same two games. The data cannot exclude a small bias, up to about 16%.
Consecutive seeds place cards more evenly than chance would; this has no visible effect on losses.

| Deals | Structural losses | Per million | 95% interval |
|---|---:|---:|---|
| uniform (SHA-256), 100M | 268 | 2.68 | 2.37 to 3.02 |
| uniform (xoshiro256**), 100M | 262 | 2.62 | 2.31 to 2.96 |
| uniform (SHA-256, stream 'r'), 100M | 253 | 2.53 | 2.23 to 2.86 |
| plspider seeds 1 to 100M | 292 | 2.92 | 2.59 to 3.27 |
| plspider seeds from 2,000,000,000 | 259 | 2.59 | 2.28 to 2.93 |
| plspider seeds at random, 100M | 270 | 2.70 | 2.39 to 3.04 |

All six equal: chi-square p = 0.633
plspider / uniform rate ratio 1.049 (95% 0.950 to 1.158), p = 0.356

Windows of 32,000 consecutive seeds holding 0 / 1 / 2 / more losses: observed [5719, 511, 20, 0], Poisson [5722.6, 504.5, 22.2, 0.7]
P(2 or more in 32,000) at the uniform rate: 0.0033
P(2 or more in 32,000) at the plspider family rate: 0.0036
seeds 1 to 32,000: 2 losses, expected 0.08, P(this many or more) 0.003
seeds 1 to 1,000,000: 8 losses, expected 2.61, P(this many or more) 0.005
seeds 1 to 10,000,000: 35 losses, expected 26.10, P(this many or more) 0.055

Blocks of 1M consecutive seeds, seeds 1 to 100M: dispersion chi-square p = 0.315; largest counts [8, 8, 7]

seeds 1-32000: card by position chi2 3600 on 5253, p=1; excess rms per cell 0.00%
seeds 1-1M: card by position chi2 3420 on 5253, p=1; excess rms per cell 0.00%
random seeds 1M: card by position chi2 5211 on 5253, p=0.656; excess rms per cell 0.00%
