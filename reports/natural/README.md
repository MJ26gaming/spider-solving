# Natural deals that can empty a column and still cannot be won

Five deals from a random stream, not constructed. Each has a legal line to an empty column (replayed by a separate program) and a proof that no line wins. **This refutes H1 for natural deals.**

| Deal (stream `xo`) | Moves to an empty column | Positions right after the last stock row | Support rule, C++ | Support rule, Python | No pruning rule at all |
|---|---:|---:|---|---|---|
| **5793627660** | 26 | 40,284 | lost | lost | **lost**: 509,432,336 positions listed, no win |
| 5026302736 | 31 | 5,466 | lost | lost | too large |
| 5291510484 | 30 | 33,500 | lost | lost | too large |
| 5740341719 | 27 | 233,127 | lost | lost | stopped at 40% for lack of memory; prepared as a work package |
| 5052037246 | 24 | 48,840 not already stuck | lost | lost | not tried |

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
- **Without either rule**, for 5793627660: `brute` listed every legal continuation. It rests only on the move rules, full comparison of positions, and columns being interchangeable once the stock is used up.
  Positions shared between groups of 16 starting positions are counted more than once, so the counts here are upper limits for the number of distinct positions. The exact result also says that this deal **never** has two empty columns, never completes a run and always keeps at least 39 cards face down.
  The standalone C checker accepted all 60 parts of its certificate `certify/no-win/5793627660.cert`, using the structural rule but not the support rule. Run again with `-u`, which switches that off as well, on a list of all 40,284 starting positions made by a Python program, it accepted all 640 parts. That is a second unpruned proof, by separate programs in two other languages. It met 411,951,049 positions, fewer than `brute` because its larger groups share more.
- For the other four, a flaw in the argument for the support rule itself would undo the proof.

## What this does not say

The five were picked from deals chosen for a late first event. They show that such deals exist, not how common they are. Adding the 46 to the structural losses only gives a slightly higher count of proven losses for this stream: at least 2,689 in a billion.
