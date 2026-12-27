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
- Second bug, found on 2026-12-27 while comparing methods: after the repair, `tools/archivew.cpp` counted completed runs twice when it filed a milestone line of a beam, and wrote outside an array from five runs on. Two of the 115 runs of a comparison crashed. Repaired and run under address sanitizer. Every published win of that program had been replayed by other programs, and no published pass had crashed (41 of 41 and 129 of 129 deals reported).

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
