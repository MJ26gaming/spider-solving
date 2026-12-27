# Bug: searches started after a completed run could not report a win

## What was wrong

`Board::position()` turned a board back into a `Position` without its completed runs. `solve()` declares a win at eight completed runs, so a search from a position with n runs done waited for eight more. With 8 - n possible, it never saw one, even with the table cleared.
A comment in the code said that runs were "not tracked here". It was found when an endgame search on deal 275127 reported six runs, ten empty columns, no hidden card, and no win.

## What it affected

| Item | Effect |
|---|---|
| **Frozen primary study and frozen replication** | **None.** They start from the untouched deal, where no run is complete, and the GPU program never converts back |
| GPU beams continued from a line of moves | None. The loader copies the packed board including its run count |
| `tools/archive.cpp`, `archive3`, `archive4`, `archivew`, `twophase` (exploratory) | **Affected.** Beams started from positions with a completed run could not succeed. Wins they reported are valid (all were replayed); they may have missed others |
| Comparison of archive measures ("0 wins" for several measures), wins per processor hour | **Understated by an unknown amount.** Do not use them to rank methods |
| Milestone statistics in stored notes | Run counts from such beams start at zero, so "most runs" can be too low, never too high. The 41 length-matched repeats reproduce the old behaviour on purpose |
| `tools/lastrow.cpp` | Called the function when listing positions the support rule could not decide; see the audit |

## Audit of every impossibility classification

| Classification | Deals | Uses the conversion? | Checked again |
|---|---:|---|---|
| Structural losses, primary and replication | 3 + 3 | No: rule on the initial deal | Python rule |
| Enumeration to the first event, primary | 5 more, 8 in all | No: packed boards, no run ever complete | All 8 listed again with the invariant on: all lost |
| Structural losses in two billion-deal screens | 2,618 and 2,643 | No: rule on the initial deal | not needed |
| Natural losses, `lastrow` | 46 | **The program contains the call, but it was never reached**: the count of positions listed that way is 0 for all 46 | Run again with the repaired program: all 46 lost, again without reaching the call |
| Five natural losses with an empty column | 5 of the 46 | No | Python program working from the deck alone; `losscheck` or unpruned listing for the smaller ones |
| Constructed lost deals | all | No: written lemma, separate checker | not needed |
| Certificates in `certify/` | all | No: `losscheck.c` shares no code | all test certificates accepted |

**No impossibility result changes.**

## Repair

- `Board::position()` returns the completed runs; the suits follow from the kings that are missing.
- **Permanent invariant: tableau cards + stock cards + 13 x completed runs = 104.** Checked at every `Board::load`, `save`, `saveCanonical`, `position`, at `Position::parse` and at the entry of `solve`; on the GPU at upload and for every state the kernels write; in `losscheck.c` and in the Python replay.
  A violation stops the program. Hand-made boards with fewer cards must say so (`Position::partial`), so this bug could not pass as a small board.

- **Second invariant, proposed by a reviewer: for every suit and rank, tableau + stock + completed runs of the suit = 2.** It finds a substituted or duplicated card that leaves the total at 104. Always checked in `Board::position`, `Position::parse`, `solve`, at GPU upload and for every state the GPU keeps (cost 0.3%, `--census 0` switches it off).
  At every processor load and save only when built with `SPIDER_DIAGNOSTIC`, because it reads all cards there (7 to 16% of the search time); the sanitizer job of the automated tests uses that build. A packed board stores only the number of completed runs, so there the check is: each suit misses the same number of copies of every rank, and these numbers add up to the completed runs. That is equivalent.

## A second counting bug, caused by the repair

`tools/archivew.cpp` added the runs completed before a beam to the runs the beam reported. That was right as long as `Board::position()` forgot the earlier runs. The repair made the reported number include them, and this one place was not adapted: runs were counted twice.

- **Same root cause?** The mistake is different, the origin the same: two parts of the program disagreed on whether "completed runs" means *since this search started* or *in the whole game*. It now always means the whole game.
- **Effect.** The sum is the index under which a milestone line is filed in an array for 0 to 8 runs. Up to 8 it only files the line under too high a number. From 9 on it reads and writes outside the array. That needs a beam that reaches at least five runs.
- **Found** when 3 of 115 archive runs of the quality-diversity comparison crashed.

| Runs of the faulty version (from the first repair to this one) | Affected? |
|---|---|
| Frozen studies, GPU searches, quality-diversity search, all loss proofs | **No.** They do not contain this code |
| `reports/open72/runs/archive_fixed.txt`, 41 deals | No access outside the array: no beam got beyond 2 runs, so the sum is at most 4 |
| `reports/replication-open/runs/archive.txt`, 129 deals | The 72 deals that stayed open: at most 4 runs, so the sum is at most 8, inside the array. The 57 won deals: possible at the moment of the win, after the winning line was found. All 57 wins were replayed by two other programs |
| Milestones in the matrices | No. `milestones.py` replays every line and counts for itself; the number in the file is ignored |
| Design comparison, 40 deals (archive 38 won) | Wins valid. A crash would have been visible as a missing result; there was none |
| Test comparison, 115 deals | 3 crashes. **All 115 were run again** with the corrected program; only the new results are reported |

**Restarts.** `archivew` starts its beams from positions with any number of completed runs. The tests below cover this from 0 to 7 runs. They now also require that the reported number of runs counts the whole game. The other tools that restart searches (`archive`, `archive3`, `archive4`, `twophase`, `trysurv`) take the maximum and never add.
**No published win, loss or count changes.**

## Tests

| Test | Result |
|---|---|
| Restart the processor search after 0, 1, ..., 7 completed runs (`Conservation.RestartsAtEveryRunCount`) | passes; after seven runs every restart wins |
| Restart the GPU search the same way, width 1,000, 1,999 positions | won after 0..7 runs: 245/250, 248/250, 250/250, 249/249, 250/250, 250/250, 250/250, 250/250 |
| Play the rest of a verified win from an arbitrary position, through five conversions (`tools/suffix_check.cpp`) | 10,477 wins of both frozen studies, 261,925 positions with 0 to 7 runs done: every one ends in a recognised win |
| One card replaced by another, or a run credited to the wrong suit (`Conservation.CensusFindsSubstitutions`) | rejected |
| GPU test build that changes the suit of one card in one state | stopped by the per-card check; the total of 104 alone does not notice |
| The old bug, a wrong run count, a wrong row count | rejected with an error |

## Corrected outcomes

- 275127: open before, won now.
- Deals won since are listed in `reports/open72/README.md`; how many the bug had hidden is not known, because later searches differ in more than the repair.
