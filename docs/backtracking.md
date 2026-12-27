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
