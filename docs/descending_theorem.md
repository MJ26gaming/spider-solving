# A stronger sufficient condition for victory

A mathematical argument written by an AI assistant, tested by programs, **not reviewed by a human mathematician and not formally verified**. No claim of novelty. It contains the finishing theorem (`h5_finishing_theorem.md`) as a special case.

Ruleset `spider4-strict-v1`. Positions are positions reached by legal play; in particular a complete face-up run never lies in a column, because it leaves at once.

> **Theorem.** Suppose the stock is used up, at least one column is empty, and in every column each card has a strictly lower rank than the card directly under it. Then the position can be won.

Gaps in rank, mixed suits and face-down cards are all allowed. The finishing theorem needs gap-free columns and all cards face up.

## Setting for the proof

A *k-run* is a suited sequence k, k-1, ..., ace, face up, at the end of a column. A column is *descending* if it meets the condition. n(s, r) is the number of cards of suit s and rank r in the columns.

**Balance (B).** For each suit s, n(s, 1) = n(s, 2) = ... = n(s, 13). It holds in every position without stock: each completed run took one card of each rank from one suit, and the full decks are balanced.
Write q(s) for this number and q for the sum over the suits. So q runs remain, there are q cards of each rank, and the game is won when q = 0.

**Lemma R (automatic removal).** Let the stock be used up and all columns be descending. Suppose a move places a k-run of suit s, 1 <= k <= 12, on a card of rank k + 1, and this completes a run, which leaves at once. Then:

1. the run is the *whole* target column, so that column becomes empty. A king is not above a card of higher rank, so in a descending column it is the first card. No face-down card is left there to turn up, and no other column changes;
2. (B) still holds, with q(s) smaller by one: the run takes exactly one card of every rank, all of suit s;
3. all other columns are descending, and the number of empty columns has not fallen;
4. among the cards of rank at most k, exactly those of the moved k-run have left. So if every card of rank k began a k-run before the move, every remaining card of rank k still does;
5. the only card of rank k + 1 that has left is the target.

*Proof.* The completed run contains the last card of the target column and a king of that column, and the king is its first card. This gives 1. The rest follows, because the run consists of one card of each rank of suit s. ∎

The removal can happen for **any** k. Example: an ace put on a column K, Q, ..., 2 of its suit completes a run already at k = 1. Runs can also leave in the middle of an exchange. Taking cards *away* from a column never completes a run in the steps below, because the card exposed has rank above k >= 1, and a complete run ends in an ace.

## Proof of the theorem

If q = 0 at any time, the game is won and we stop. This is not repeated below.

**Claim C(k), k = 1, ..., 13.** By legal moves we reach a position in which all columns are descending, at least one column is empty, (B) holds, and every remaining card of rank k begins a k-run.

*C(1).* Nothing lies on an ace in a descending column. So each ace is the last card of its column, and last cards are face up. No move is made.

*C(k) implies C(k + 1), for 1 <= k <= 12.*

**Fact (F).** While every card of rank k begins a k-run, all cards of rank at most k lie in k-runs: there are q k-runs and q cards of each of these ranks. So a card lying directly on a card of rank k + 1 has rank at most k, has a card of higher rank than k under it, and is therefore the first card of a k-run.

(a) *Every k-run onto a card of rank k + 1.* Let h be the number of k-runs that do not lie on a card of rank k + 1. If h > 0, at most q - h cards of rank k + 1 carry a k-run, and by (F) nothing else can lie on one, so at least one of the q cards of rank k + 1 is the last card of its column, hence face up. Move one of the h runs onto it.
It is one unit and the move is legal. The column it leaves stays descending (or becomes empty; or turns up a card, which changes no rank). The target column stays descending.
- *No run completes.* Then h falls by one.
- *A run completes and leaves.* By Lemma R, (B), the descending columns, the empty column and "every card of rank k begins a k-run" persist. The run that left was one of the h, and the card of rank k + 1 that left carried nothing before the move, so again h falls by one (and q falls by one).

So (a) ends after at most h moves, with h = 0: each of the q cards of rank k + 1 carries exactly one k-run.

(b) *Suits.* Call a card of rank k + 1 *wrong* if the run on it has another suit; let w be the number of wrong cards. Suppose w > 0 and let x be wrong, of suit s, carrying a run of suit s'. By (B), suit s has equally many k-runs and cards of rank k + 1. The card x of suit s does not carry a k-run of suit s, so some k-run of suit s lies on a card y
that is not of suit s. So y is wrong, and y is not x. Let E be an empty column. Three moves:

1. the run on x goes to E. No run can complete: E holds a k-run only, and k <= 12. Now x is the last card of its column; if it was face down it turns up, and it has rank k + 1, so nothing completes;
2. the run on y (suit s) goes onto x. **This may complete a run.** Then x's column becomes empty (Lemma R). y is now the last card of its column and face up;
3. the run in E (suit s') goes onto y, which is in another column than x and untouched by step 2. The card y has rank k + 1, so the move is legal. **This too may complete a run**, if y has suit s'; then y's column becomes empty.

E is empty again, whatever happened in 2 and 3. All columns are descending, and (B) holds by Lemma R. Every remaining card of rank k begins a k-run, and every remaining card of rank k + 1 carries one: a run that left took its own card of rank k + 1 with it, and h is still 0.
The card x is right or gone, y is right, wrong or gone, and no other card changed. So w falls by at least one. The choice of the next pair uses only (B) and h = 0, both of which hold again. So (b) ends with w = 0.

(c) *Turning up.* If a card z of rank k + 1 is face down, it carries the k-run of its suit. Lift the run into the empty column; z turns up. Put the run back; it is legal. A run completes here only if z is a king: the cards under a face-down card are face down, and a run must be entirely face up. Then Lemma R applies with k = 12. The number of face-down cards of rank k + 1 falls each time.

Now every remaining card of rank k + 1 is face up and carries the k-run of its suit, so it begins a (k + 1)-run. This is C(k + 1).

*End.* By C(13) every remaining king begins a complete run. Complete runs leave at once, so no king remains: q = 0. ∎

**What the first version of this page missed.** It mentioned removal only at k = 12. A reviewer pointed out that it can happen at the first step. The program always handled this, and the statement is unchanged; the argument was incomplete.

## Corollary for several empty columns

An *inversion* is a card lying directly on a card of equal or lower rank. *Pieces* of a chain (consecutive ranks, any suits) are its suited stretches; a face-down card counts as a piece by itself.

> **Corollary 1.** Let the stock be used up and e columns be empty. Cut every column above each inversion. Suppose the parts cut off are chains, there are p <= e - 1 of them, and they can be taken off (upper parts of a column first) so that the j-th has at most 2^(e - j) pieces. Then the position can be won.

**Carrying lemma.** A chain of m pieces at the end of a column can be carried to an empty column if m <= 2^f, where f counts the other empty columns. *Proof.* Induction on f; for f = 0 the chain is one piece and moves as one unit. For f > 0 carry the upper pieces, at most 2^(f-1), to a spare column with the f - 1 others,
carry the lower pieces, at most 2^(f-1), to the target the same way, and carry the upper ones on top of them. A run can complete only when the whole of K, ..., ace of one suit comes together. In a chain only its first card can be a king, so this happens only when the last piece arrives, and the run is then the whole chain: the target is empty and all other columns are as intended. ∎

*Proof of Corollary 1.* When the j-th part moves, f = e - j. After all p parts, every column is descending and at least e - p >= 1 are empty. Apply the theorem. ∎

## Gaps above an inversion

Call a card *covered* if it is the lower card of an inversion or lies anywhere below such a card. All other cards are *accessible*; they form the last descending part of each column. Let m be the lowest rank of a covered card.

> **Corollary 2.** Let the stock be used up and e >= 1 columns be empty. Delete, in thought, all cards of rank below m, but keep a card of rank m - 1 that then lies directly on the end of a column that still has an inversion, counting it as one piece. Consider everything above the lowest remaining inversion of each column, and cut it at every inversion **and at every gap**. Suppose this gives p <= e - 1 chains,
> and they can be taken off (upper ones first) so that the j-th has at most 2^(e - j) pieces. Then the position can be won.

*Proof.* **Phase 1: sort the cards below m.** Run the induction of the theorem up to C(m - 1). Steps C(k) to C(k + 1) with k + 1 <= m - 1 concern only cards of rank below m, which are all accessible, so whatever lies on a card of rank k + 1 has lower rank, and (F), (a), (b), (c) hold word for word. (B) holds as before.
The columns are no longer descending as a whole, so Lemma R needs a second look. A completed run contains an ace, which is accessible, and it is suited and consecutive, so it contains no inversion and all its cards are accessible. Its king is the first card of the last descending part. The run is therefore the whole last part of its column. If the king lay on an inversion, the inversion disappears with it, and the next part of the column becomes accessible (its last card may turn up).
The newly accessible cards have rank at least m, so they do not matter to phase 1: no step up to C(m - 1) puts anything on a card of rank m or higher. The number of empty columns does not fall. So C(m - 1) is reached.

In phase 1 no card of rank m - 1 or higher moves, except those in runs that complete. All cards of rank below m - 1 now lie on a card of rank m - 1. So each column holds its original cards of rank at least m, in place, followed by nothing or by one (m - 1)-run whose first card was there from the start. (Columns that lost a complete run have less.) The run is one piece, whatever its length.

**Phase 2.** The chains counted in the statement are what now lies above the remaining inversions; turning cards up can only join pieces. Carry each to an empty column of its own, in the planned order, skipping those that left in phase 1. Each has at most 2^(e - j) pieces with at least e - j other empty columns. Afterwards all columns are descending and one is empty. Apply the theorem. ∎

Corollary 2 contains Corollary 1: the chains are never more, and never have more pieces.

**With three empty columns:** any position whose cards above inversions, after the low cards are ignored as described, form one chain of at most 4 pieces, or two chains of at most 4 and 2 pieces (two parts, or one part with one gap). **With four:** up to three chains, of at most 8, 4 and 2 pieces.

Three empty columns alone are not enough for any conclusion here. Whether every position with three empty columns and no stock can be won is open; nothing on this page suggests it.

## Tests

`core/include/spider/descend.hpp` carries out the proofs; `tools/descend_test.cpp` checks every move with separate rules. In half of the positions long suited stretches were planted, so that runs complete early.

| Test | Positions | Failures |
|---|---:|---:|
| Theorem | 2,386,455 | 0 |
| Corollary 1, where it applies | 2,179,901 | 0 |
| Corollary 2, where it applies | 3,229,866 | 0 |
| of these not covered by Corollary 1 | 615,171 | 0 |

Runs that left at step k = 1, 2, ..., 12 of the induction in the first test: 72,860 / 83,817 / 95,190 / 108,463 / 123,970 / 142,108 / 163,519 / 195,517 / 256,960 / 414,753 / 936,345 / 5,461,795. While face-down kings were turned up: 2,405,720. During an exchange: 7,274,507.

Two programming errors were found by these tests (a card turned up too early, a face-down king forgotten). A third set of failures came from generated positions with a complete run buried in a column, which cannot arise in play.

## Does the stronger mathematics help a real search?

**Separate question, measured separately. Answer: hardly.**

On 2,000 winning lines of the primary study (cards left when the condition first holds; 10th, 50th, 90th percentile):

| Condition | Cards left |
|---|---|
| Finishing theorem (chains) | 13 / 26 / 39 |
| Descending theorem | 13 / 26 / 39 |
| Corollary 1 | 26 / 39 / 52 |
| Corollary 2 | 26 / 39 / 52 |
| Greedy program, old and new | 52 / 65 / 78 |

Every position that a beam search kept after the last stock row, development deals 0 to 299 (`tools/condpos.cpp`; the search is not influenced):

| | Width 50 | Width 200 |
|---|---:|---:|
| Positions | 551,779 | 1,729,272 |
| Finishing theorem | 7.4% | 10.7% |
| Descending theorem | 8.3% | 12.3% |
| Corollary 1 | 17.0% | 26.9% |
| **Corollary 2** | **17.9%** | **28.0%** |
| Greedy program, old | 42.2% | 63.3% |
| Greedy program, new | 42.6% | 64.2% |
| Positions Corollary 2 settles and Corollary 1 does not | 4,454 | 18,471 |
| **Positions Corollary 2 settles and the old greedy program does not** | **5** | **2** |
| Deals with any position settled, old / new greedy program | 200 / 201 | 268 / 268 |

So Corollary 2 covers about one position in a hundred more than Corollary 1, and practically nothing that the greedy program did not already finish. On 200 hard primary deals at width 200 no kept position met any condition (1,157,279 positions): there the search fails long before such positions appear.
The value of the corollaries is that they are static and proven, not that they win more deals. Neither three-empty position of `reports/open72/e3/` satisfies them.
