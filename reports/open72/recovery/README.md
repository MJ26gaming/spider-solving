# Why the two tables disagreed, and what was recovered

An independent review compared `reports/phase3/unresolved_deals.csv` with the milestone matrix and found that the older table credits more deals with a first empty column (69 against 61), two empty at once (46 against 15) and a completed run (45 against 12).
The matrix should have said so itself. This page gives the cause and the repair. No frozen result and no older file was changed.

## Cause

**The older searches stored a count, not the moves.** The figures come from the notes of two exploratory runs of `tools/archive.cpp` (`research-archive`: 45 s, width 200, K = 2; `research-archive-2`: 120 s, width 500, K = 4; both 2 threads, at most 12 million positions).
Each note holds the largest number of empty columns and completed runs met anywhere, including inside the beams. The runner kept a move line only for a win. The matrix accepts only lines that can be replayed, and it was filled from later, shorter and differently ordered searches.

| Possible cause | Finding |
|---|---|
| Missing trajectories | **Yes, the main cause.** Nothing was stored except the counts |
| Algorithm or effort differs | **Yes, the reason the matrix did not find them again.** Later passes used one thread, at most 3 million positions, or other orders |
| Nondeterminism | **No in the search, yes in its length.** The search is deterministic, but it stops on the clock. Repeated for 45 s on a busier machine it gets less far and misses late milestones |
| Different definitions | No. Both count empty columns at one moment and runs removed |
| Counting or reporting error | None in the older table. The error was in the matrix page, which did not mention the older observations |

## Repeat

`tools/archivew.cpp` is the original program plus the moves to each record; it makes the same decisions in the same order. `tools/recover.sh` stops it by the recorded number of positions and beams instead of the clock.
A repeat is compared with the stored note in six numbers: positions, beams, first stage with an event, most empty columns, fewest hidden cards, most runs. See `compare.txt`.

Files: `archive1.txt`, `archive2.txt` (the two settings, length matched), `archive1_clock.txt` (a first attempt limited by the clock, kept because its lines are valid), `firstempty.txt` (lines from a search for first empty columns that had been left outside the repository).
Every line was replayed by `python/spiderlab/milestones.py`.

## Reading the matrix now

A number is a replayable witness. `seen` means an earlier search counted the milestone but no line survives. `unknown` means neither. The rows at the bottom give both totals. `seen` is not evidence of the same rank as a witness.

One correction to the review: the older table does record an empty column for deal 996642 (one, at stage 5). The deals without any were 266265, 300092 and 614167.
