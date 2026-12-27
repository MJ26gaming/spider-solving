# Which ranks can hold the columns: structure of blocking certificates

Continues `blocking_sets.md`; notation as there. Mathematics about certificates and constructed deals. How often things happen in random deals is kept apart, in the last two sections.
The corollary was proposed by a reviewer; the other statements and proofs were written by an AI assistant. Checked by programs, **not reviewed by a mathematician**.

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

*Proof.* **One rank is impossible:** ten columns end in ten different cards of S, and a rank has eight.

**At most five blocked ranks.** Let A = S without K; A is not empty. Put all cards of ranks r + 1, r in A, in the layout (at most 40), and end every layout column with a card of S, using each rank of S at least once and at most eight times. That takes at most 50 of 54 places; the rest is arbitrary.
Set t = 6 for these cards and t = 0 for all others. At every stage the last locked cards are the ten ends. Condition 1 holds. Condition 2: no free card has a rank r + 1, no end has one because S is independent, and layout cards carry nothing but themselves. Condition 3: for r in A with r < Q no card of rank r + 1 < K is free; such an r exists, since S = {Q} is excluded, Q and K are neighbours, and S has two elements.

**Six blocked ranks.** Then the 48 cards of ranks r + 1 and the ten ends do not fit into the layout, and rows must help. This leaves eight sets: the seven independent sets of six ranks among A..Q, and {A, 3, 5, 7, 9, J, K}. Let the layout consist of the 48 cards of ranks r + 1 and six cards of ranks in A, those six not at the ends. Let row 1 be ten cards of ranks in A, and row 5 ten cards of S with every rank of S.
Lock everything except the cards of the one remaining rank in rows 1 to 4. At stage 0 the ends have ranks r + 1; these are no neighbours either, and nothing is free. From row 1 on the last locked cards have ranks in S, all cards of ranks r + 1 lie under them, and the only free rank is not of the form r + 1.
What a last locked card can carry along depends on the suits; the program shuffles the cards until the conditions hold. ∎

`python -m spiderlab.blockranks` builds a deal for each of the 596 sets, checks its certificate against the conditions, and has the separate order-rule program condemn the deal: 596 of 596.

**So the bound of seven cannot be improved**, neither by the number of cards of a rank, nor by suits, column heights or the order of exposure. These constraints matter in one place only: from six blocked ranks on, the layout alone is too small.

## 3. The greatest certificate, and all rank sets of one deal

> **Theorem 2.** If t and u are valid certificates of a deal, so is their maximum, card by card. So a deal with a certificate has a greatest one.

*Proof.* Let v = max(t, u). A card free under v is free under t and under u. The last locked card of column m under v is the higher one of those under t and u.
*Condition 1* is clear. *Condition 2:* let w be the last locked card of column k under v, say it is the one of t, and let z carry w under v. Fewer cards are free under v, so z carries w under t too. If z is a king there is nothing to show. Otherwise no card of rank(z) + 1 is free under t, hence none under v. Suppose the last locked card y of another column m under v has rank(z) + 1. If y is the last one under t, this contradicts condition 2 for t. If not, y is the last one of u and lies above the last one of t, so it is dealt and free under t, which also contradicts condition 2 for t.
*Condition 3:* the free cards under v are among those under t; if a king carries w under v, then under t too, and the missing rank stays missing. ∎

The same proof works if only certificates with B(t) contained in a fixed set S are admitted, because every last locked card of v is one of t or of u. So **for each S there is a greatest certificate within S, or none**, and it is found by opening locks until all conditions hold (`blockranks.within`). This decides for every deal exactly which rank sets are possible.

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

This is a rigorous lower bound for the probability that a random deal cannot be won, about one in 3.75 million, that needs no computer search and no sample.

| Check | |
|---|---|
| Same formula against listing all arrangements of four small decks | equal fractions |
| Expected in a billion deals / found in the sample of section 5 | 266.8 / 281 (0.9 standard deviations) |

**What is missing.** The family is 8% of the losses seen by the rule. The others need temporary locks, and no exact count is known for them. As an upper bound the method is useless: the last stage alone allows a one-rank lock with probability 0.024, so nearly all of the rarity comes from the earlier rows.

## Open

1. An exact or asymptotic count of one-rank locks with temporary help.
2. A non-trivial upper bound for the probability that any blocking certificate exists.
3. Is there a blocking certificate exactly when the order rule condemns a deal? They agreed on 33,338 deals; a proof is missing.
4. Can a deal without any certificate be lost for a reason of the same simple kind once a column has been emptied?
