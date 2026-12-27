# The 72 deals left open by the first million

**Exploratory.** Deals of the finished primary study; nothing here changes the frozen results.

- `matrix.md`: for each deal and milestone, the number of moves of the shortest stored line that reaches it, or `unknown`.
- `witnesses.csv`: those lines with their decks. Each was replayed by `python/spiderlab/milestones.py`, which shares no code with the searches.
- `open72.txt`: the 72 deals. `open_c.txt`: those still undecided after the archive passes. `runs/`: raw output of each pass.

**No entry is "proven unreachable".** The proof methods did not close any of these deals, so a missing milestone means only that no search found it.
Milestones come from different kinds of search with different effort per deal; the counts must not be read as rates.
