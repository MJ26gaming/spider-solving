# The 72 deals left open by the first million

**Exploratory.** Deals of the finished primary study; nothing here changes the frozen results.

- `matrix.md`: for each deal and milestone, the number of moves of the shortest stored line that reaches it; `seen` if an earlier search counted it but kept no line; else `unknown`.
- `recovery/`: why the first version of this matrix showed fewer milestones than `reports/phase3/unresolved_deals.csv`, and the repeated searches that recovered the lines.
- `witnesses.csv`: those lines with their decks. Each was replayed by `python/spiderlab/milestones.py`, which shares no code with the searches.
- `open72.txt`: the 72 deals. `open_c.txt`: those still undecided after the archive passes. `open_d.txt`: the 56 undecided after the GPU passes. `runs/`: raw output of each pass.

**No entry is "proven unreachable".** The proof methods did not close any of these deals, so a missing milestone means only that no search found it.
Milestones come from different kinds of search with different effort per deal; the counts must not be read as rates.

## Chained search on the GPU

Starting positions reached by the archive search on the processor (up to about 1,500 per deal, 75,104 in all) were each continued by a full beam on the GPU.

| Width | Starts | GPU time | Deals won |
|---:|---:|---:|---|
| 1,000 | 75,104 | 102 s | 112609, 187384, 189715, 293166, 343992, 614167, 948593 |
| 8,000 | 64,716 | 610 s | 149493, 286302, 686456, 697989 |

Eleven deals in 0.2 GPU hours, not counting the processor time for the starting positions. All lines were replayed twice (`gpulines.py`, `certify/wincheck.py`). The frozen beam of width 1,000,000 had failed on all of them from the first position.

**293166** is one of the eleven. **664806** is still open: beams of width 100,000 from all 101 positions of its milestone lines, width 1,000,000 from 25 of them and width 50,000 from 1,500 archive positions found no win.
