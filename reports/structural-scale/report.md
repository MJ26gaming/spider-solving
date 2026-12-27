# Structural losses at larger scale: cost and recommendation

The structural rule needs no search, so it can screen huge numbers of random deals. It gives a lower bound on the share of unwinnable deals, that is, an upper bound on winnability.

## Measured throughput

| Program | Deals/s |
|---|---:|
| CPU, one thread, xoshiro256** dealing | 1.14 million |
| CPU, 7 threads, xoshiro256** | 7.8 million |
| CPU, 6 threads, SHA-256 dealing (the study's generator) | 1.07 million; dealing is about 85% of the cost |
| GPU, dealing alone | 174 million |
| GPU, dealing and check | 4.7 million |

The GPU program finds exactly the same 262 losses among 100 million deals as the CPU. It is slower than the CPU: 97% of its time is the check, an irregular fixpoint with
early exits, which keeps most lanes of a GPU wave waiting for the slowest one. A bit-parallel rewrite might change this, but the CPU cost below makes it unnecessary.

## Projected cost (estimates, 7 CPU threads)

| Deals | xoshiro | SHA-256 | Expected losses | 95% interval half-width of the rate |
|---:|---:|---:|---:|---:|
| 100 million | 13 s | 1.5 min | 260 | 12% |
| 1 billion | 2.1 min | 15 min | 2,600 | 3.9% |
| 10 billion | 21 min | 2.6 h | 26,000 | 1.2% |

Memory is constant and storage is about 220 bytes per loss (6 MB at 10 billion).

## Recommendation

Run **1 billion deals with xoshiro256\*\*** (about 2 minutes) and confirm every reported loss with the separate Python checker. More is not useful yet:

- 300 million deals already give 783 losses, 2.61 per million. That bounds the structural share within about 7%. A billion makes it 4%.
- The open question is not this rate but the 72 deals of the primary million that no rule and no search has settled. No number of extra structural deals narrows that gap.
- Repeat the count only when a stronger rule exists. The chain rule adds no initial deal among 1 million.

Not launched; awaiting approval as instructed.
