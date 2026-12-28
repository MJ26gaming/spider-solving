# Proof-guided backtracking

`tools/backtrack.cpp`. Input: every stored line of the open deals (`tools/all_lines.py`). It finds out where each line became hopeless, and what else could have been played before.

## What is proved, and how

1. **Earliest lost position.** Every position of a line is tested with the support certificate and the order rule (`proofs.md`). If a position is condemned, no play from it wins. All later positions of the line are reached by play from it, so they are lost as well, whether or not the rule sees it at them. The output counts the later positions the rule does not see.
2. **Going back.** From the last position P not condemned, all legal play is listed: every move, stock rows included. Moves into condemned positions, or into positions proved lost before, are not followed. Let S be the set of positions met.

   > **Closed sets.** If the listing ends, S contains no won position, and every legal move from a position of S leads into S or to a lost position, then every position of S is lost.

   *Proof.* Suppose some play from a position of S wins. If it ever leaves S, it enters a lost position, from which no play wins. So it stays in S. But S contains no won position. ∎

   **Cycles** need no special treatment: the argument is about the set, not about an order of its positions. It does not matter in which order the positions were found or that some can be reached from each other.
   In particular a position is never called lost merely because its successors "were seen before": a set counts only as a whole, after the listing has ended.
3. If S is closed, all of S is remembered as lost and the position before P is tried. If the listing is cut at the limit, **nothing** is concluded. P is then the *decision point*: the last position of the line not known to be lost.
4. For the decision point and all positions before it, all other legal successors are listed, those known to be lost are dropped, and the rest are written out as starting lines, nearest to the decision point first.

Positions are compared in full, byte by byte; hash values only choose a table slot. With stock left, columns are not interchanged. With no stock left they are sorted.
The verdict of a line says nothing about the deal, unless its first position is lost.

`certify/winless DECK -a "MOVES"` proves the same claim for a single position, written separately in C.

## Results

Input: 304 stored lines of the deals open at the time, most of them ending in an empty column or a completed run without a win. Limits: closed sets of at most a few hundred thousand positions.

| | |
|---|---:|
| Lines with a position proved lost | 159 of 304 |
| Different first lost positions, all confirmed by `certify/winless -a` | 157 |
| Lines where a closed set moved the decision point further back than the certificate alone | 15 |
| Positions in closed sets, all proved lost | 9,081 |
| Alternative starting positions written out | 105,024 |
| Of these tried with beams of width 8,000 | about 50,000 |
| **Open deals won from them** | **7** (three with the 300 nearest alternatives per deal, four more with up to 3,000 further ones) |

The seven are 301926, 793619, 948832 and then 150631, 230614, 561690, 885494, all from the replication study. In three of them 233 to 416 alternatives win: the deal is not hard from the right place, but every stored line had passed that place. 363814 stayed open at this width; none of its 3,950 alternatives won. (It was won later with wider beams, see below.)
All wins are exploratory and replayed from the first position (`reports/replication-open/runs/backtrack_*.txt`). The evidence for the lost positions is in `reports/backtracking/`.

**Wider beams.** Up to 200 alternatives per open deal, spread evenly over their list, were tried again with beams of width 64,000: 7,019 starts, 643 s on the GPU. Nine win, in **four more open deals**: 79838 and 323993 of the primary study, 637769 and 820409 of the replication. The first three have a single winning start each, 31, 66 and 32 steps before the decision point; 820409 has six, 0 to 11 steps before it.
All were replayed from the first position (`runs/backtrack_wide.txt`). 820409 had been near the top of the list for a proof of loss, because its play is narrow until the fourth row. Narrow play is no sign of a loss.

**The five deals without a list.** 94195, 251408, 288734, 479906 and 775710 had no alternatives because lines had been stored only at a first emptied column or completed run, and no CPU search recorded either on them. `tools/deeplines` stores the deepest lines regardless: all 150 contain a position proved lost, and 2,546 alternatives came out. Beams of width 64,000 won from none of them (75 s). Two of the five, 94195 and 251408, have since been proved lost. 288734, 479906 and 775710 stay open; the failed beams say nothing about them.

**All alternatives with wide beams.** The remaining 18,559 alternatives of the deals still open, width 64,000, 2,142 s: eight win, in **three more deals**: 363814 (3 starts), 167936 (4) and 885840 (1). For 363814 none of 3,950 alternatives had won at width 8,000.
Backtracking has now won 14 deals. Every alternative listed so far for a deal still open has been tried at width 64,000.
