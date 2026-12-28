# Class decomposition and perfect indexing for four-suit Spider

This note is self-contained. `codec.h` implements it; `pyindex.py` is a second implementation written from it.

## 1. Positions and moves

Cards are (suit, rank), rank 0 (ace) to 12 (king), two copies of each, copies identical. A position is: stock rows dealt `s` in 0..5; per column `i` of ten, a face-down count `d_i` and a card sequence whose first `d_i` cards are face down; and the number of runs removed per suit. Face-down cards of column `i` are always the first `d_i` cards dealt to it, so they are determined by `d_i`.

A move takes a suffix of a column that is face up, of one suit, descending by one, and puts it on a column whose top card is one rank higher, or on an empty column. A deal (only if `s < 5` and no column is empty) adds one stock card to each column. After either, a complete K..A suit run on top of a column is removed and an exposed face-down card is turned up. When `s = 5`, columns with `d_i = 0` are interchangeable and positions are identified up to their permutation.

## 2. Decomposition

- **Layer** `L = (s, d_0..d_9, removed runs per suit)`.
- **Break**: face-up cards `z` directly under `h` with `rank(z) != rank(h) + 1`.
- **Frozen part** of column `i`: the face-up cards up to and including the upper card of its highest break; if it has no break, the lowest face-up card when `d_i > 0`, and nothing when `d_i = 0`. **Anchor**: the top frozen card. **Movable cards**: all above the frozen part.
- **Class** `K = (L, F)`: `F` is the tuple of frozen parts; for `s = 5` those of columns with `d_i = 0` form a multiset.
- **Progress** `g` = cards turned up + runs removed. **Rank** `R = 128 (200 s + g) + (127 - b)`, `b` = number of breaks (determined by `F`).

**Lemma A.** A transition that keeps the layer creates no break. It is a move turning up nothing and removing nothing. Inside the moved run there is no break; the junction on the destination is one rank higher or the column is empty. So only the junction under the run disappears, a break or not.

**Lemma B.** A transition that keeps the layer and the number of breaks keeps the class. By Lemma A no break was destroyed. So the moved run lies above the source's frozen part: it contains no break; its bottom card is not the upper card of a break (that break would be destroyed); and it is not the lowest face-up card over face-down cards without breaks (a card would turn up, changing the layer). The destination only gains cards above a junction that is not a break, or is empty. Every frozen part is unchanged.

**Theorem 1 (order).** Every transition `p -> q` has `K(q) = K(p)` or `R(q) > R(p)`. A deal raises `200 s + g` by at least 138; a layer change without deal turns up a card or removes a run, raising `g`; both outweigh the second term, which lies in [0,127]. Within a layer, Lemma A gives `b(q) <= b(p)`, and Lemma B gives the same class when they are equal.

**Corollary.** Classes of one rank have no transitions between them. Processing ranks in increasing order, each class is complete, apart from moves inside it, when its rank is reached.

## 3. What varies inside a class

**Lemma C.** (a) The multiset `M` of movable cards is the same for every position of a class. (b) On a column with an anchor of rank `a`, the movable cards have ranks `a-1, a-2, ..., a-k`. On a column with nothing frozen they are `s, s-1, ..., s-k+1` for some `s`.

*Proof.* (a) `L` fixes which cards are on the table (all dealt cards minus removed runs) and which are face down; `F` fixes the frozen ones; `M` is the rest. (b) Above the frozen part there is no break, so each card is one rank below the card under it. ∎

So a position of class `K` is given by (i) for each column a **choice**: the number `k` in `0..a` (anchored), or empty or a pair `(s, k)` with `1 <= k <= s+1` (not anchored; 92 choices); and (ii) for each rank `r`, the suits of the rank-`r` movable cards, listed over the columns that hold rank `r`, in column order. By (b) each column holds at most one card of each rank, and by (a) exactly `m_r` columns hold rank `r`, where `m_r` counts rank `r` in `M`, and the listed suits are an arrangement of the fixed suit multiset of that rank.

## 4. The index

**Column order.** Columns are taken as: the non-interchangeable ones by position, then the interchangeable ones (`s = 5`, `d_i = 0`) sorted by frozen part. Neighbours with identical frozen part are **tied**: they can be swapped without changing the position.

**Canonical form.** Among tied columns, assign contents in non-decreasing order of (choice, suit sequence read from the frozen card upward). Every position has exactly one such form.

**Layout number.** A layout is a sequence of choices that uses each rank `r` exactly `m_r` times and is non-decreasing across tied columns. Let `C(j, c, rem)` be the number of ways to complete from column `j`, given remaining counts `rem` and, if column `j` is tied, the previous choice `c`:
`C(10, ., rem) = [rem = 0]`, `C(j, c, rem) = sum over choices x >= c that fit rem of C(j+1, x, rem - x)`.
The layout number is the number of layouts that precede this one lexicographically: the sum over columns `j` of `C(j+1, x, rem_j - x)` for every admissible `x` smaller than the chosen one. Let `N = C(0, 0, m)`.

**Suit number.** For rank `r` let `P_r` be the number of distinct arrangements of its suit multiset, numbered lexicographically (first holder most significant). With `stride_0 = 1`, `stride_{r+1} = stride_r P_r`, `S = stride_13`, the suit number is `sum_r stride_r * (arrangement number of rank r)`.

**Index** `I = layout * S + suit number`, in `[0, N S)`.

**Theorem 2 (injective).** Two different positions of a class (up to the symmetry) have different indices. They have different canonical forms. `I` determines the layout number and the suit number, since the latter is below `S`. Lexicographic numbering determines the layout from its number, and the mixed radix determines each rank's arrangement. Layout and arrangements determine every column's movable cards, and with `K` the position. ∎

**Theorem 3 (complete).** Every position of the class has an index in `[0, N S)`: by Lemma C its choices form a layout counted by `N`, and its suits are counted by the `P_r`. So a bit array of length `N S` can record any subset of the class exactly. Indices that are not canonical (tied columns with equal choice and unsorted suits) or whose position is never reached are simply never set.

**Exactness.** The bit array is a dictionary with no hashing and no collisions: bit `I` is set if and only if the position with index `I` was inserted.

## 5. Enumeration

For each rank in increasing order, for each class of that rank with waiting positions: keep two bit arrays, *reached* and *waiting*. Take any waiting index, rebuild the position, generate all transitions. A successor of the same class sets *reached*, and *waiting* if it was new. Any other successor sets the bit in the *reached* array of its own class, which has a higher rank. Stop when nothing waits.

**Theorem 4.** Every reachable position is expanded exactly once. Induction on a path from the deal, as in Theorem 1: a successor either joins the class being closed, which ends only when nothing waits, or is recorded in a class of higher rank not yet processed. A position belongs to one class and has one bit there. ∎

No position is discarded for any reason other than being already recorded.

## 6. Checkpoints

Waiting positions are stored as compressed bit pages in immutable files. A batch processes some classes of one rank, writes their successors to new files, syncs them, then appends one checksummed block to a ledger naming the classes processed, the files produced and the classes in them; that append is the commit. Input files are deleted only after all classes of their rank are committed. After an interruption, anything not named by a complete commit block is removed and the batch is redone. Redoing is exact because no batch modifies its inputs.

**Coverage audit** (`audit_bm.py`): every class named as receiving positions is processed exactly once; none receives positions after being processed; every file produced is consumed or still present with its checksum. The run is complete only if nothing waits.

## 7. Limits of the argument

The move rules of section 1 are assumed to be the game being studied, and hardware and file system not to corrupt data silently. Configuration space sizes are computed with overflow checks and limited to 2^46.
