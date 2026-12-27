# Preliminary report, 2026-12-26

**Question.** What share of random four-suit Spider deals can be won with perfect information, under strict rules
(no dealing onto empty columns, finished runs removed at once)?

**Result so far.** On 10,000 validation deals, used once with a pipeline fixed beforehand, 9,999 were won and verified: winnability is
at least **99.95%** (exact one-sided 95% bound). On random deals generally it is not 100%: 80 of 30,000,000 exploratory deals are proven lost, so
winnability is at most about 99.9998% (exact one-sided 95% bound). The true value lies between; the solver's unresolved deals (4 of 20,000) are probably mostly lost.

This supports the ">99.9%" hypothesis on an independent uniform sample. It is preliminary: the million-deal study has not been run.

| | Measured |
|---|---|
| CPU, 8 workers, 10,000 dev deals | 86.0% within 0.1 s, 99.13% within 1 s, 99.72% within 10 s, 99.90% within 60 s, 99.96% within 600 s |
| Median / P90 / P99 / P99.9 solve time (cumulative over stages) | 0.011 / 0.275 / 0.96 / 66 s |
| Same deals on the GPU | 99.93% in 94 s wall |
| Equal beam width 1000, 1,000 deals | CPU 39.6 s (8 workers), GPU 11.7 s |
| Equal beam width 4000, 1,000 deals | CPU 173.8 s (8 workers), GPU 42.8 s |
| CPU node rate | about 690,000 expansions/s and 12 million children/s per core |
| GPU | about 310-480 million children/s end to end; 1.5 billion/s for the bare kernel |
| Solutions re-checked in Python | 31,375, none invalid |

**Estimated, not measured.** One million deals: about 2.7 hours on the GPU. CPU only: about 4.7 hours to reach the 10 s stage and about 8 hours to reach 60 s.

**Unknown.** Whether dev 2309, 2464, 7539 and validation 1832 are lost; the rate of losses the structural certificate cannot see; energy use.

Per-experiment reports with CSVs and plots are in the neighbouring folders.
