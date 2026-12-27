# The 72 deals left open by the first million

**Exploratory.** Deals of the finished primary study; nothing here changes the frozen results.

- `matrix.md`: for each deal and milestone, the number of moves of the shortest stored line that reaches it; `seen` if an earlier search counted it but kept no line; else `unknown`.
- `recovery/`: why the first version of this matrix showed fewer milestones than `reports/phase3/unresolved_deals.csv`, and the repeated searches that recovered the lines.
- `witnesses.csv`: those lines with their decks. Each was replayed by `python/spiderlab/milestones.py`, which shares no code with the searches.
- `open72.txt`: the 72 deals. `open_c.txt`: those still undecided after the archive passes. `open_now.txt`: those undecided now (written by `tools/update_counts.py`). `e3/`: the two three-empty positions. `runs/`: raw output of each pass.

**Three deals are proven lost: 300092, 266265 and 990676.** 990676 is the first that can empty a column and still cannot be won (`docs/proofs.md`, listing through events). 266265 follows from the order rule in `docs/proofs.md` applied to its first position (`order_266265.txt`): no column can ever be emptied. The rest of this paragraph is about 300092 (`lost.txt`). No column can ever be emptied and no run completed, so the deal cannot be won and all milestones about empty columns and runs are unreachable. (Whether all its cards can be turned face up is not covered by the proof and stays unknown.) Two programs reached this separately: `tools/firstevent.cpp` (`exact_300092.txt`, support rule on all 18,897,414 positions of the last stage) and `certify/losscheck.c` (`losscheck_300092.txt`, all 288 parts accepted, supply rule). They share the method of listing positions up to the first event, but no code, and use different rules for the last stage.
Milestones come from different kinds of search with different effort per deal; the counts must not be read as rates.

## Deal 363814: two empty columns against completed runs

The question was whether keeping empty columns, rather than spending them on runs, would help. All 189 distinct positions along the stored lines to one and two empty columns and to one and two runs were continued by GPU beams of width 16,000, under nine sets of evaluation weights (a completed run and an empty column each made cheaper or dearer).

| Weights | Starts that reach 0 / 1 / 2 runs | Won |
|---|---|---:|
| Ordinary; empty columns worth 2, 4 or 8 times as much; runs worth twice as much | 92 / 38 / 59 | 0 |
| Runs worth 0.3 times as much or nothing, with or without dearer empty columns | 92 / 72 / 25 | 0 |

**Dearer empty columns changed nothing, cheaper runs made things worse.** What decides is the position held when the fourth stock row is dealt: from there on, the two-run line gives two runs under the ordinary weights and the two-column line gives one.
**All these lines are dead ends, provably.** By the support certificate with the order rule (`tools/lineloss.cpp`), the first-column line is lost from move 25 of 35 at the latest, the two-column line from move 37 of 56 and the two-run line from move 68 of 91. A win of this deal, if there is one, must leave these lines earlier. The deal itself is undecided.

## Chained search on the GPU

Starting positions reached by the archive search on the processor (up to about 1,500 per deal, 75,104 in all) were each continued by a full beam on the GPU.

| Width | Starts | GPU time | Deals won |
|---:|---:|---:|---|
| 1,000 | 75,104 | 102 s | 112609, 187384, 189715, 293166, 343992, 614167, 948593 |
| 8,000 | 64,716 | 610 s | 149493, 286302, 686456, 697989 |
| 20,000 | 58,716 | 1,366 s | 664806 |

Then every position along the stored milestone lines, from the third stock row on:

| Width | Starts | Deals won |
|---:|---:|---|
| 100,000 and 30,000 | 204 (lines of two deals) | 135347, 275127 |
| 20,000 | 8,415 | 31539, 40528, 46725, 94902, 113475, 187034, 274983, 446627, 641297, 746454, 934700, 965906 |

Later passes with the same method, from lines stored in the meantime (from the third row on, then from the second):

| Width | Starts | GPU time | Deals won |
|---:|---:|---:|---|
| 60,000 | 5,132 | 622 s | 4318, 102132, 337946, 343070, 613994, 864587, 895396 |
| 60,000 | 1,097 | 135 s | 295595, 601518, 605170, 948500 |
| 60,000 | 125 | 10 s | none |
| 60,000 | 557, from the repaired archive search and the first row on | 62 s | none |

The repaired archive search itself (`runs/archive_fixed.txt`, 41 deals, 120 s each) won none. Both methods have stopped yielding on the deals still open.

**The first two tables: 26 deals in about 0.7 GPU hours**, not counting the processor time for the starting positions. Lines that reach milestones gave far more wins per start than archive positions in general. All lines were replayed twice (`gpulines.py`, `certify/wincheck.py`). The frozen beam of width 1,000,000 had failed on all of them from the first position.

**293166** and **664806** are among them. Milestone counts in `matrix.md` now include milestones passed on the way to a win; every win passes the empty-column and run milestones, so they are not independent evidence.
