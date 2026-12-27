# Which ranks can hold the columns: structure of blocking certificates

Continues `blocking_sets.md`; notation as there. Mathematics about certificates and constructed deals. How often things happen in random deals is kept apart, in the last two sections.
The corollary was proposed by a reviewer; the other statements and proofs were written by an AI assistant. Checked by programs, **not reviewed by a mathematician**.
**The general theory with full proofs is now in `blocking_theory.md`**; this page keeps the results for the standard game and the observed deals.

For a certificate t let **B(t)** be the set of ranks of the last locked cards w(0, 5), ..., w(9, 5) of the ten columns at the last stage, kings included. A rank in B(t) other than K is called *blocked*.

## 1. No two neighbouring ranks

> **Corollary.** B(t) contains no two neighbouring ranks. So it is an independent set of the path A - 2 - ... - K, and has at most seven elements.

*Proof.* Let r and r + 1 be in B(t), with w(k, 5) of rank r and w(m, 5) of rank r + 1. Each column has one last locked card, so k ≠ m. A card carries itself, so condition 2 applies to z = w(k, 5): it is no king, hence no w(m, 5) with m ≠ k may have rank r + 1. Contradiction. ∎

The same holds at every stage s, for the last locked cards of that stage.
A path with 13 vertices has C(14 - k, k) independent sets with k elements: 13, 66, 165, 210, 126, 28, 1 for k = 1..7, together 609.

> **Addition.** If r in B(t) is not K, then all eight cards of rank r + 1 are locked for ever, and each lies under the last locked card of its column.

*Proof.* At stage 5 every card is dealt. By condition 2 none of rank r + 1 is free, and by the corollary none is a last locked card. ∎

## 2. Exactly 596 sets occur

> **Theorem 1.** An independent set S is B(t) for some deal and some valid certificate t if and only if it has at least two elements. There are 596 such sets.

*Proof.* One rank is impossible, because ten columns end in ten different cards and a rank has eight. The rest is theorem 2 of `blocking_theory.md`: arrange the cards so that no move other than dealing is ever possible and the last row has the rank set S. The program uses another construction, with fewer locked cards. ∎

`python -m spiderlab.blockranks` builds a deal for each of the 596 sets, checks its certificate against the conditions, and has the separate order-rule program condemn the deal: 596 of 596.

**So the bound of seven cannot be improved**, neither by the number of cards of a rank, nor by suits, column heights or the order of exposure. These constraints matter in one place only: from six blocked ranks on, the layout alone is too small.

## 3. The greatest certificate, and all rank sets of one deal

> **Theorem 2.** If t and u are valid certificates of a deal, so is their maximum, card by card. So a deal with a certificate has a greatest one.

*Proof.* `blocking_theory.md`, theorem 5. (The first proof on this page used the uncorrected definition of *carry*.) ∎

The same holds if only certificates with B(t) contained in a fixed set S are admitted. So **for each S there is a greatest certificate within S, or none**, found by opening locks (`blockranks.within`). To realize S *exactly* can need more: see theorem 7 there. For minimal S both agree.

**Different certificates of one deal can have different rank sets, even of different size.** Deal 5391573013 of stream `xo` has exactly two minimal ones: {A, 8, K} and {A, 8, T, Q}. The greatest certificate has the latter.
"Smallest" has several meanings. Dropping single locked cards as long as the conditions hold can bring in a rank: from {3, 6} in deal 5365759901 it leads to {3, 6, K}, although {3, K} is possible. Finding a certificate with the fewest cards was not attempted.

## 4. Six blocked ranks can be necessary

> **Theorem 3.** There is a deal that has a valid certificate, and in which every valid certificate has the six blocked ranks A, 3, 5, 7, 9, J. Six is the greatest possible number.

*Proof.* Six is the maximum: seven elements are possible only for {A, 3, 5, 7, 9, J, K}, which contains K. Take a deal with these properties: (a) row 5 has a card of each of the ranks 3, 5, 7, 9, J, K; (b) for each r in {A, 3, 5, 7, 9, J} some column has cards of odd rank r and otherwise only even ranks.
Let t be valid. No even rank e is in B(t): by (a) a card y of rank e + 1 lies on top of some column m. If y is free, condition 2 fails for the column whose last locked card has rank e. If y is locked, it is a last locked card, and B(t) has neighbouring ranks. So B(t) has only odd ranks, and the columns of (b) force all six.
A deal with (a), (b) and a certificate (every card locked for ever) is `reports/order-screen/six_needed.txt`; it was found by random filling. The program confirms that of all 609 sets exactly two work for it, {A, 3, 5, 7, 9, J} with and without K. ∎

In that deal no legal move other than dealing exists at any time. It is an extreme case, not a typical loss.

## 5. The observed losses

3,338 losses of the billion-deal screen; `reports/order-screen/rank_sets.csv`, `tools/rankfamilies.py`. *A description of this sample, not a statement about all deals.*

| Fewest blocked ranks in any certificate | Deals |
|---|---:|
| 1 | 3,240 |
| 2 | 98 |
| 3 or more | 0 |

- 3,327 deals have one minimal rank set, 11 have two. The table in `blocking_sets.md` describes the greatest certificate, which can use more ranks than needed.
- **The three deals with more than two blocked ranks do not need them:**

| Deal | Greatest certificate | Minimal rank sets |
|---|---|---|
| 5125480807 | 2 7 J K | {2, 7, K}, {7, J, K} |
| 5365759901 | 3 6 Q | {3, 6}, {3, K} |
| 5391573013 | A 8 T Q | {A, 8, K}, {A, 8, T, Q} |

- **The three deals in which no column ends in a locked king** (5365759901, 5391573013, 5906263545) all have another certificate in which some do. 5906263545 has {9, Q} and {9, K}. In all three a queen that arrives late covers the kings: the greatest certificate then sees queens as last cards, and no king is an open place for them. No deal of the sample needs a certificate without kings.

## 6. An exact probability

Take the simplest family. **The lock of rank r from the start** (r = A..J): every layout column contains a card of rank r or a king, and all eight cards of rank r + 1 lie in the layout, each under the last such card of its column. By the first construction of theorem 1 the deal is then lost.

Only three kinds of cards matter: X (rank r or king, 16 cards), Y (rank r + 1, 8 cards) and the rest. In a column of h cards the allowed patterns are counted by

    P_h(x, y) = sum over n = 0..h-1 of x (1 + x + y)^n,

where n is the number of cards under the last X. The number of allowed patterns of the whole deck is the coefficient of x^16 y^8 in P_6^4 P_5^6 (1 + x)^50, out of 104! / (16! 8! 80!). This gives **2.42557 x 10^-8** for each of the eleven ranks.

Two such locks at once have probability 6.5 x 10^-15 (ranks r and r + 1) or 1.1 x 10^-15 (other pairs), counted in the same way with five kinds of cards. By Bonferroni's inequalities

> **2.668128 x 10^-7 <= P(some lock from the start) <= 2.668130 x 10^-7.**

This is a rigorous lower bound for the probability that a random deal cannot be won, about one in 3.75 million, that needs no computer search and no sample. **With one temporary rank it rises to 1.0365 x 10^-6** (`blocking_theory.md`, theorem 11).

| Check | |
|---|---|
| Same formula against listing all arrangements of four small decks | equal fractions |
| Expected in a billion deals / found in the sample of section 5 | 266.8 / 281 (0.9 standard deviations) |

**What is missing.** The family is 8% of the losses seen by the rule. Locks with one temporary rank add 25% and are now counted exactly as well. For the remaining two thirds no exact count is known. As an upper bound the method is useless: the last stage alone allows a one-rank lock with probability 0.024, so nearly all of the rarity comes from the earlier rows.

## Open

See `blocking_theory.md`, section 10.
