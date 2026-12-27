# Natural deals that can empty a column and still cannot be won

Five deals from a random stream, not constructed. Each has a legal line to an empty column (replayed by a separate program) and a proof that no line wins. **This refutes H1 for natural deals.**

| Deal (stream `xo`) | Moves to an empty column | Positions right after the last stock row | Proof, C++ | Proof, Python |
|---|---:|---:|---|---|
| 5026302736 | 31 | 5,466 | all condemned | all condemned |
| 5291510484 | 30 | see `lastrow.txt` | all condemned | PY1 |
| 5052037246 | 24 | | all condemned | PY2 |
| 5740341719 | 27 | | all condemned | PY3 |
| 5793627660 | 26 | | all condemned | PY4 |

Decks and moves: `witnesses.csv`. All 46 proven deals: `lostdeals.txt`.

## How they were found

1. **Screen.** One billion random deals (`xo`, indices 5,000,000,000 to 5,999,999,999). The structural rule gives, for each deal, a lower bound on the number of stock rows before any column can be emptied or run completed.
   2,643 deals can never do either. That agrees with 2,618 in the separate billion of `reports/structural-billion/`. **22,920 deals need all five rows.**
2. **List** all play up to the last stock row. No event is possible before it, so the listing is complete. Deals with more than 300,000 positions were given up on.
3. **Condemn** each position after the last row with the support rule, which holds with empty columns too.

| Outcome for the 22,920 | Deals |
|---|---:|
| Proven lost | 46 |
| Listing finished, some position resists the rule | 46 |
| Listing too large, nothing concluded | 22,828 |

Of the 46 lost deals, 14 can never empty a column or complete a run. For the other 32 the proof allows events, and a search found an empty column in five. In the remaining 27 none was found, which proves nothing.

## The proof, and what it rests on

- **Listing before the last row:** complete comparison of positions; only positions condemned by the structural rule are dropped.
- **After it:** the support rule (`docs/proofs.md`). Its C++ version was compared with exact results on 92.6 million small positions. The Python version, `checksupport.py`, was written from the text, shares no search code and needs only the deck.
- **Not available:** a check by listing all play without the support rule. It was tried on 5026302736: 22 of 91 parts were accepted by `losscheck`, then groups of positions outgrew 14 GiB. A flaw in the argument for the support rule itself, not in a program, would affect all five.

## What this does not say

The five were picked from deals chosen for a late first event. They show that such deals exist, not how common they are. Adding the 46 to the structural losses only gives a slightly higher count of proven losses for this stream: at least 2,689 in a billion.
