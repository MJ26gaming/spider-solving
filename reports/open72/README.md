# The 72 deals left open by the first million

**Exploratory.** Deals of the finished primary study; nothing here changes the frozen results.

- `matrix.md`: for each deal and milestone, the number of moves of the shortest stored line that reaches it; `seen` if an earlier search counted it but kept no line; else `unknown`.
- `recovery/`: why the first version of this matrix showed fewer milestones than `reports/phase3/unresolved_deals.csv`, and the repeated searches that recovered the lines.
- `witnesses.csv`: those lines with their decks. Each was replayed by `python/spiderlab/milestones.py`, which shares no code with the searches.
- `open72.txt`: the 72 deals. `open_c.txt`: those still undecided after the archive passes. `open_now.txt`: those undecided now (written by `tools/update_counts.py`). `e3/`: the two three-empty positions. `runs/`: raw output of each pass.

**Three deals are proven lost: 300092, 266265 and 990676.** 990676 is the first that can empty a column and still cannot be won (`docs/proofs.md`, listing through events). 266265 follows from the order rule in `docs/proofs.md` applied to its first position (`order_266265.txt`): no column can ever be emptied. The rest of this paragraph is about 300092 (`lost.txt`). No column can ever be emptied and no run completed, so the deal cannot be won and all milestones about empty columns and runs are unreachable. (Whether all its cards can be turned face up is not covered by the proof and stays unknown.) Two programs reached this separately: `tools/firstevent.cpp` (`exact_300092.txt`, support rule on all 18,897,414 positions of the last stage) and `certify/losscheck.c` (`losscheck_300092.txt`, all 288 parts accepted, supply rule). They share the method of listing positions up to the first event, but no code, and use different rules for the last stage.
Milestones come from different kinds of search with different effort per deal; the counts must not be read as rates.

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
