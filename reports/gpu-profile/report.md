# Where the GPU solver spends its time

RX 9070 XT, 1,000,000 beam positions in flight, `--fanout 40`. Input: the dev deals that reached each width in `dev-10k-gpu`
(10,000; 1,127; 120; 16; the first 8 at width 1,000,000). Branch `phase3`; the frozen solver is unchanged. Measured with `--profile 1`, which waits for the
GPU after every phase; total time agrees with unprofiled runs within 2.5%.

## Share of time, clearing as in the frozen study

| Phase | 200 | 2,000 | 16,384 | 131,072 | 1,000,000 |
|---|---:|---:|---:|---:|---:|
| Expand: generate, score, hash, look up duplicates | 49.3% | 75.3% | 80.3% | 75.6% | 81.1% |
| Stock-deal pools: select, copy, clear tables | **39.4%** | 7.8% | 2.0% | 1.3% | 0.9% |
| Build the next beam | 6.6% | 10.0% | 11.2% | 12.6% | 12.4% |
| Select top positions | 2.6% | 5.1% | 4.6% | 7.8% | 3.6% |
| Clear per-level tables | 1.4% | 1.2% | 1.4% | 1.7% | 1.4% |
| Load, transfers, host logic, output | <1% | <1% | <1% | <1.5% | <1% |

| Occupancy | 200 | 2,000 | 16,384 | 131,072 | 1,000,000 |
|---|---:|---:|---:|---:|---:|
| Deals of a batch still running, mean over levels | 72.5% | 77.7% | 80.0% | 81.4% | 100% |
| Beam positions filled | 72.2% | 75.1% | 74.7% | 71.8% | 87.3% |
| Time in levels with under 10% of deals running | 1.6% | 2.0% | 1.9% | 0% | 0% |
| Children per second, end to end | 223M | 347M | 404M | 443M | 457M |

## The bare kernel against end to end

An extra kernel that only generates, scores and hashes children (no tables, no output) takes 67 to 70% of the expand phase at widths 200 to 131,072:
650 to 860 million children/s on real beams. The milestone figure of 1.5 billion/s came from random-walk positions, each loaded once and expanded many times,
so it leaves out loading positions and overstates what search can reach.
Reading the duplicate tables adds 17 to 20% of the expand phase, writes and the final append the rest.
The gap is therefore mostly real evaluation work on uneven positions, then table access. The split between these causes is only as fine as the table above. It is not transfers, synchronisation or stragglers.

## One improvement found

At width 200 the solver cleared tables with one runtime call per deal and stage. Clearing them all in one kernel:

| Width | Frozen | Batched clears | Speed-up |
|---:|---:|---:|---:|
| 200 (10,000 deals) | 31.2 s | 19.1 s | 1.64 |
| 2,000 (1,127 deals) | 20.2 s | 18.9 s | 1.07 |
| 16,384 (120 deals) | 13.8 s | 13.7 s | 1.01 |

Win rates agree within run-to-run spread (8,828 to 8,905 of 10,000 at width 200 over all runs of all variants).
**Estimated** effect on a million-deal study: 9,400 GPU seconds become about 8,000 (15% less). Not used for the replication, which must run the frozen code.

## Ideas that did not help

| Idea | Result |
|---|---|
| Skip clearing for finished deals | no measurable change; clearing was 1 to 2% of time, not the bottleneck I had suspected |
| Larger visited table (50 to 400 entries per position) | no change in wins or speed |
| Larger per-level table (48 or 96 instead of 24) | "crowded table" events fall from 15.3 million to 8,000 at width 200, yet wins do not change beyond noise |

The last row matters for the primary study: nearly every batch there carries the crowded-table note. It means some duplicate positions entered a beam. It cannot create a
false win, and this test finds no visible loss of wins.

## What could still be gained

Expansion dominates, so the next factor must come from evaluating fewer children (reject by score before hashing on the GPU, as the CPU does) or from cheaper scoring.
Refilling finished slots could recover at most the 20 to 28% idle share. For hard deals neither matters much: a different search helps far more (see the phase report).
