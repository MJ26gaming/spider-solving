# The 72 deals left open by the first million

**Exploratory.** Deals of the finished primary study; nothing here changes the frozen results.

- `matrix.md`: for each deal and milestone, the number of moves of the shortest stored line that reaches it; `seen` if an earlier search counted it but kept no line; else `unknown`.
- `recovery/`: why the first version of this matrix showed fewer milestones than `reports/phase3/unresolved_deals.csv`, and the repeated searches that recovered the lines.
- `witnesses.csv`: those lines with their decks. Each was replayed by `python/spiderlab/milestones.py`, which shares no code with the searches.
- `open72.txt`: the 72 deals. `open_c.txt`: those still undecided after the archive passes. `open_now.txt`: those undecided now (written by `tools/update_counts.py`). `e3/`: the two three-empty positions. `runs/`: raw output of each pass.

**No entry is "proven unreachable" yet.** For 300092 one complete proof exists (`losscheck_300092.txt`, all 288 parts accepted) that no column can be emptied and no run completed. It is counted as unknown until a second program has finished the same proof.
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

**26 deals in about 0.7 GPU hours**, not counting the processor time for the starting positions. Lines that reach milestones gave far more wins per start than archive positions in general. All lines were replayed twice (`gpulines.py`, `certify/wincheck.py`). The frozen beam of width 1,000,000 had failed on all of them from the first position.

**293166** and **664806** are among them. Milestone counts in `matrix.md` now include milestones passed on the way to a win; every win passes the empty-column and run milestones, so they are not independent evidence.
