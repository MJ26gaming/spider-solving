# Blocking certificates in Spider: theorems and exact probabilities

A self-contained text for a mathematical reader. State of 2026-12-27.

**Status.** Written by an AI assistant for this project; a reviewer proposed the independent-set corollary and the generalization. Checked by programs, **not reviewed by a mathematician and not formally verified**. The related work we found is in section 9; the search was short, so **we make no claim of novelty**.
Section 10 says for each statement whether it has a full written proof, needs a computation, or is a conjecture. Probabilities here are mathematical statements about uniformly random deals. Sample counts appear only in section 8, as a comparison.

## 1. The game

**Generalized Spider** has these parameters:

- R ranks 1 (ace) to R (king), R ≥ 3; U suits; m copies of each card; so M = U m cards of each rank and N = R M cards in all;
- C columns with a *layout* of L ≥ C cards, at least one card in each column, only the last card of a column face up;
- D *stock rows* of C cards, so L + D C = N.

A **move** takes a *unit*: the last cards of a column, face up, of one suit, each one rank lower than the card below it. It puts the unit on an empty column or on a last card whose rank is higher by one than that of the unit's lowest card, of any suit. A face-down card that becomes last is turned up. If no column is empty, the next stock row may be dealt, one card onto each column. A face-up suited sequence from R down to 1 at the end of a column (a *run*) is removed. The game is won when all cards are removed.

**Standard Spider**: R = 13, U = 4, m = 2, M = 8, C = 10, L = 54 (four columns of six, six of five), D = 5.

*Stage* s: s rows are dealt, s = 0..D. The *pile* of a column at stage s consists of the layout and stock cards dealt to it so far, bottom first, whether or not they are still there. An **event** is the first moment at which a column is empty or a run is completed. **Without an event the game is not won.** Before it no king moves, because a king needs an empty column.

## 2. Certificates

**Definition.** A *labelling* t gives each card x a number t(x) in {0, ..., D + 1}. At stage s the card x is *locked* if t(x) > s. A dealt card that is not locked is *free*. (D + 1: locked for ever. Values up to the row that brings x say nothing; we write 0 for them.) F(s) is the set of free cards, as (rank, suit) pairs. w(k, s) is the highest locked card of the pile of column k.

A locked card z **carries** w = w(k, s) if z is w or below w in the same pile, and any two *neighbouring locked* cards y above v, from w down to z, satisfy: y is a stock card; y and v have one suit; rank(y) < rank(v); and for every rank strictly between, F(s) has a card of that rank and suit.

A rank r is **open for** column k at stage s if some card of F(s) has rank r or some w(j, s) with j ≠ k has.

**Definition.** t is a **certificate** if for every stage s

1. in every column at least one layout card is locked;
2. if z carries w(k, s), then z is a king or rank(z) + 1 is not open for k;
3. for no suit does F(s) contain all R ranks; and if a king carries w(k, s), then some rank below rank(w(k, s)) in that suit is missing in F(s).

> **Theorem 1 (soundness).** If a deal has a certificate, no event can happen. The deal cannot be won.

*Proof.* Otherwise consider the first moment at which (i) a card moves that is locked at the current stage, or (ii) a column becomes empty, or (iii) a run is completed. Until then every locked card lies where it was dealt. (Free cards that were dealt between locked ones may have left.)

(ii) The column loses a locked layout card, by condition 1. It leaves in a move or in a completed run, so (i) or (iii) happens too.

(i) The moved unit contains a locked card of one column k only, since locked cards lie in their own columns, and with it everything above, so also w = w(k, s). Let z be its lowest locked card. We show that z carries w. The unit has one suit and falling ranks. If y is a layout card of the unit and v the next locked card below it in the unit, then v is a layout card too, and y was dealt above it. So v is still face down as long as y has not left: contradiction. Hence y is a stock card. The cards of the unit between v and y are free and have exactly the ranks between.
If z is not the lowest card of the unit, the next lower card of the unit is free and has rank(z) + 1, against condition 2. If z is the lowest card, it is no king, because no column is empty, and the unit goes onto a last card of rank(z) + 1 in another column j. That card is free, or it is locked and then the highest locked card w(j, s), because locked cards above it would still lie there. Both contradict condition 2.

(iii) If the run has no locked card, F(s) has all ranks of a suit, against condition 3. Otherwise let w = w(k, s) be its highest and z its lowest locked card. As in (i), z carries w. If z is no king, the next lower card of the run is free with rank(z) + 1, against condition 2. If z is a king, all cards of the run above w are free, against condition 3. ∎

**Remark.** The word *neighbouring locked* matters. With neighbouring *pile* cards, as in the first version of this work, the theorem is false; `blocking_sets.md` has the example.

## 3. Which rank sets are possible?

For a certificate t let **B(t)** be the set of ranks of w(1, D), ..., w(C, D): the ranks in which the columns end, among locked cards, at the last stage. We say t realizes B(t) *exactly*.

> **Proposition 1.** B(t) contains no two consecutive ranks. The same holds at every stage. Moreover ⌈C/M⌉ ≤ |B(t)| ≤ min(C, ⌈R/2⌉). If r < R is in B(t), all M cards of rank r + 1 are locked for ever, each below the highest locked card of its column.

*Proof.* Let w(k, s) have rank r and w(j, s) rank r + 1. Then j ≠ k, and w(k, s) carries itself and is no king, so condition 2 is violated. The bounds: C different cards have ranks in B(t), M cards per rank; and an independent set of a path with R vertices has at most ⌈R/2⌉ elements. The last part: at stage D all cards are dealt; by condition 2 no card of rank r + 1 is free, and by the first part none is a highest locked card. ∎

> **Theorem 2 (realization).** Let L ≥ 2C - 1 and C ≥ 2m. A set S of ranks is B(t) for some deal and some certificate t **if and only if** S has no two consecutive ranks and ⌈C/M⌉ ≤ |S| ≤ C.

*Proof.* Necessity is proposition 1. For sufficiency we build a deal in which *all cards locked for ever* is a certificate. Call the ends of the layout columns row 0. It is enough that

(a) each row 0, ..., D has a rank set without consecutive ranks, and row D has the rank set S;
(b) no stock card lies directly on a card of its suit whose rank is higher by one.

Then nothing is ever free. By (b) and since the cards between must be free, w(k, s) is carried by itself only. Condition 1 holds because every column has a layout card, condition 2 by (a), and condition 3 because F(s) is empty and R > 1.

*Choice of the rows.* Choose C cards with rank set exactly S for row D; possible since |S| ≤ C ≤ M|S|. There remain N - C = D C + (L - C) cards, o of odd and e of even rank. Cut each class into as many full rows of C cards as possible. Fewer than C are left in each class, so the number of full rows is at least (o + e - 2(C - 1))/C ≥ D - 1 + 1/C, because L - C ≥ C - 1. It is an integer, so at least D. Use D of them as rows 0, ..., D - 1, the odd ones first. The ranks in such a row have one parity, so no two are consecutive. The remaining L - C cards go below the ends of the layout, in any order.

*Order within a row.* Build the rows from row 0 upwards. Suppose row s - 1 lies. A card of row s must avoid the columns that show the next higher card of its suit: at most m columns, and each column is forbidden for at most m cards. So the bipartite graph of allowed places has all degrees at least C - m ≥ C/2 on both sides, and by Hall's theorem a perfect matching. ∎

**Standard Spider.** 54 ≥ 19 and 10 ≥ 4, so the theorem applies. There are 609 non-empty sets without consecutive ranks, Σ C(14 - k, k) for k = 1..7. The 13 with one element fail, since ⌈10/8⌉ = 2. **Exactly 596 rank sets occur**, up to seven ranks.

**What the parameters do.**

- *Layout capacity, suits, stock and order of exposure give no further necessary condition* once L ≥ 2C - 1 and C ≥ 2m.
- *Below 2C - 1 there are real obstructions.* For R = 3, U = 3, m = 1, C = 4, D = 1, so L = 5 = 2C - 3, the set {1, 3} satisfies all simple bounds but no deal realizes it (all 9!  = 362,880 deals checked). The same happens for L = C with R = 3, U = 2, m = 1, C = 3, D = 1.
- *The bound is not necessary.* In 23 of 33 small games with C ≤ L < 2C - 1 every admissible set was realized. Free cards can help there: some sets are realized although no deal realizes them with all cards locked.

**Remark (what these deals look like).** If everything is locked for ever, no move other than dealing is possible at any time. So theorem 2 is a statement about which *patterns* exist. It says nothing about typical lost deals.

> **Theorem 3 (six ranks can be necessary).** In standard Spider there is a deal that has a certificate, and for which B(t) contains the six non-king ranks 1, 3, 5, 7, 9, 11 for every certificate t. No certificate of any deal has more than six non-king ranks.

*Proof.* A set without consecutive ranks among 1..12 has at most six elements. Consider a deal with

(a) in row 5 a card of each of the ranks 3, 5, 7, 9, 11, 13;
(b) for each r in {1, 3, 5, 7, 9, 11} a column whose cards have rank r or an even rank.

Let t be a certificate. Suppose an even rank e is in B(t). By (a) a card y of rank e + 1 is the last card of some pile at stage 5. It is free or a highest locked card; the first contradicts proposition 1 (last part), the second its first part. So B(t) has odd ranks only, and the six columns of (b) force the six ranks.
A deal with (a), (b) and a certificate, columns bottom first, the last five cards from the stock:

```
Ah Ad As Ad Ac 2d | 6c 8d Ac Ah As      Kc 4d Ks Qs Qc | Ts 2d 9d Jh Kc
3d 3d 3h 3s 3c 6s | 2s 2h 3h 3c 3s      6d Kh 6d 4s 6c | Qh 8s 7h Ks 7s
5c 5s 5c 5d 5s Ts | 4c 8s 5h 5d 5h      4d 2h Kd Kh 4c | Qs 6h Kd Jc Js
7c 7c 2c Th 7s Qd | Qd Tc 7d 7h 7d      2s 4h 4s Td 8c | 4h 8h 9s 9c 9s
Td 9d 8c 2c 8d | Th 6h 9h 9h 9c         6s Qc Js Jc 8h | Tc Qh Jd Jd Jh
```

All cards locked for ever is a certificate; that is a finite check of the six rows. ∎

## 4. The algebra of certificates

Write t ≤ u if t(x) ≤ u(x) for all cards. Fix a deal; V is the set of its certificates.

> **Lemma 1 (unlocking).** Let u be a certificate, t a labelling, u ≤ t, and s a stage.
> (a) If z carries w_t(k, s) under t, z is no king and rank(z) + 1 is open for k under t, then under u no card of this pile at or above z is locked at stage s.
> (b) t satisfies condition 1 and condition 3 at stage s.

*Proof.* What is locked under u is locked under t, so what is free under t is free under u.

*A shortened carrying chain.* (*) Let z carry w_t under t, and suppose some card of the pile at or above z is locked under u. Let w' be the highest such card and z' the lowest. They are locked under t, so they belong to the chain of locked cards from z up to w_t; and w' = w_u(k, s). Two cards that are neighbours among the cards locked under u have between them, in the chain of t, only cards free under u, and between those only ranks free under t, hence under u. So the chain conditions hold under u: z' carries w' under u. If z' ≠ z, the chain card directly below z' is free under u; its rank is rank(z') + 1, or the gap above rank(z') is filled by free cards. In both cases a free card of rank(z') + 1 exists under u, and z' is no king: this violates condition 2 for u. So z' = z.

(a) Suppose the claim is false. By (*) z carries w_u(k, s) under u. Rank(z) + 1 is open for k under t. If by a free card, it is free under u. If by w_t(j, s), this card is either w_u(j, s) or free under u. So rank(z) + 1 is open for k under u, against condition 2 for u.

(b) Condition 1: u locks a layout card in every column, so t does. Condition 3: if F_t(s) had all ranks of a suit, F_u(s) would too. Suppose a king z carries w_t under t and all ranks below rank(w_t) in the suit are free under t. If some card at or above z is locked under u, then by (*) z carries w' = w_u under u; the ranks below rank(w') are taken by chain cards above w', which are free under u, by the gaps between them, and by the ranks below rank(w_t). So all are free under u, against condition 3. If no card at or above z is locked under u, the same argument shows that F_u(s) has all ranks up to the king, again against condition 3. ∎

**The unlocking algorithm.** Start with t = D + 1 everywhere. For s = 0, ..., D: as long as some z violates condition 2 at stage s, set t(x) = s for all cards of the pile at or above z that are locked at s. If condition 1 or 3 fails at some stage, stop without a result.

> **Theorem 4 (greatest certificate).** Every step of the algorithm keeps u ≤ t for every certificate u. So if the algorithm stops without a result, the deal has no certificate. Otherwise its result is a certificate and the greatest one. The result does not depend on the order of the steps.

*Proof.* At the start u ≤ t. By lemma 1 (a) the cards opened at stage s satisfy u(x) ≤ s, so u ≤ t still holds. By lemma 1 (b) a failure of condition 1 or 3 is impossible if a certificate exists. Setting labels to s does not change which cards are locked at earlier stages, so the finished stages stay correct, and the result is a certificate. It lies above every certificate, and there is only one such. ∎

> **Theorem 5 (join-semilattice).** If t and u are certificates, so is their maximum, card by card. So V, if not empty, is a finite join-semilattice with a greatest element. With an added least element it is a lattice, in which the meet of t and u is found by running the algorithm from the card-by-card minimum.

*Proof.* Let v = max(t, u), so t ≤ v and u ≤ v. Suppose z violates condition 2 for v at stage s. By lemma 1 (a), applied to t and to u, all cards at or above z are free under t and under u, hence under v. But w_v(k, s) is locked under v. Contradiction. Conditions 1 and 3 hold for v by lemma 1 (b).
For the meet let p be the card-by-card minimum. The proof of theorem 4 works from any starting labelling that lies above the certificates considered. So the algorithm started at p gives the greatest certificate below t and u, or shows that there is none. ∎

**The minimum itself can fail.** Take three ranks, one suit, two copies, no stock, two columns with 1 2 3 in this order from the bottom. The labelling that locks everything except one 1 is a certificate; so is the one that locks everything except one 2. In the minimum 1 and 2 are both free, and a run on a 3 is no longer excluded: condition 3 fails.

> **Theorem 6 (the order rule is the greatest certificate).** The order rule (`proofs.md`; `core/include/spider/stuck.hpp`), applied to the first position of a deal, condemns the deal if and only if it has a blocking certificate.

*Proof.* The order rule keeps a set M of cards that may have moved, empty at first, and works stage by stage. At each stage it repeats: if from the highest card w of a column that is not in M one can go down through neighbouring cards not in M to a card z, by the steps in the definition of *carries*, and rank(z) + 1 is the rank of a dealt card of M or of the highest card outside M of some column, then all cards from z upwards enter M. It gives up if a column lies in M completely, or if a king is reached this way and M has all ranks below w in its suit. Otherwise it condemns the deal.
Put t(x) = the stage at which x enters M, and D + 1 if it never does. This is the unlocking algorithm, except for three points of wording.
*(1)* The rule also looks at the highest card of column k itself. That card is w, and rank(z) + 1 > rank(w), so it makes no difference.
*(2)* The rule gives up when a *column* is completely in M, condition 1 asks for a locked *layout* card. In a stage, whatever enters M takes along everything above it. So if at some stage all layout cards of a column are in M, then at the stage when the last of them entered, the whole pile was in M, and the rule gave up then.
*(3)* The rule does not test whether M has all ranks of a suit. It need not: a king never enters M, since a chain that reaches a king ends there.
So the rule condemns the deal exactly if the algorithm yields a certificate, that is by theorem 4 exactly if one exists. ∎

### Exact and restricted rank sets

> **Theorem 7.** For each column k let S(k) be a set of ranks. If a certificate exists with rank(w(k, D)) in S(k) for all k, there is a greatest one with this property.

*Proof.* Run the algorithm and, at stage D, also open w(k, D) whenever its rank is not in S(k). If u is a certificate with the property, u ≤ t, then w_t(k, D) ≠ w_u(k, D), so this card is free under u at stage D, and u ≤ t is kept. The rest is as for theorem 4. ∎

- **Restricted**, B(t) ⊆ S: take S(k) = S for all k. One run of the algorithm decides it. The family of these S is closed under supersets.
- **Exact**, B(t) = S: some column must end in each rank of S. So S is exactly realizable in a deal if and only if, for some choice of different columns k(r) for r in S, theorem 7 with S(k(r)) = {r} and S(k) = S otherwise gives a certificate. That is at most C!/(C - |S|)! runs.
- **The two differ.** The greatest certificate with B(t) ⊆ S can use fewer ranks although S is exactly realizable. Example: three ranks, one suit, two copies, no stock, columns 1 1 3 and 2 2 3. For S = {1, 3} the greatest certificate ends in 3 and 3. Opening the first 3 gives one that ends in 1 and 3.
- For *minimal* S both notions agree: if B(t) ⊆ S and no proper subset of S is restrictedly realizable, then B(t) = S.

## 5. One rank from the start: exact probability

From here on standard Spider and a uniformly random deal. Fix a rank r, 1 ≤ r ≤ 11. Let X stand for a card of rank r or K (16 cards), Y for rank r + 1 (8 cards).

**Event E(r).** All eight Y lie in the layout, every layout column has an X, and every Y lies below the last X of its column.

*Then the deal is lost:* lock for ever the last X of each column and everything below it in the layout. All highest locked cards are layout cards, so they carry only themselves; Y is never free and never a highest locked card; and no suit is ever complete among the free cards, since every Y is locked. Conditions 1 to 3 hold.

**Counting.** Only the pattern of X, Y and other cards matters. The allowed columns of h cards have the generating function

    G_h(x, y) = Σ (n = 0..h-1)  x (1 + x + y)^n,

n being the number of cards below the last X. Therefore

> **Theorem 8.** P(E(r)) = [x^16 y^8] G_6^4 G_5^6 (1 + x)^50 / (104! / (16! 8! 80!)) = 2.42557208... × 10^-8.

The number is a ratio of integers, evaluated exactly (`blockprob.py`).

## 6. One temporary rank: exact probability

Most natural locks are not complete at the start: some column has to be held by another rank until a stock row brings the final card. The simplest such family can still be counted exactly, with **any** number of rows before completion.

Fix r and a temporary rank q, both in 1..11, |r - q| ≥ 2. There are 90 such pairs. Let W stand for rank q + 1. A layout column is *good* if it has an X and all its Y lie below the last X, otherwise *bad*.

**Event T(r, q).**
1. All Y lie in the layout.
2. In each layout column some card of type X or q lies above all Y and all W of the column (and exists also if there are none).
3. There is a bad column. Let c be the first row after which every bad column has received an X from the stock; such a row exists.
4. Rows 1, ..., c - 1 contain no W.

> **Theorem 9.** T(r, q) implies that the deal is lost.

*Proof.* Let a(k) be the last X or q in the layout of column k. In a good column let f(k) be the last X of the layout, in a bad one the first X from the stock. In a bad column a(k) has rank q; otherwise it would be the last X, and by 2 the column would be good. Labels: D + 1 for the layout cards up to f(k) in good columns, for the layout cards up to a(k) in bad ones, and for f(k); c for the remaining layout cards up to a(k) in good columns; 0 for all others.

*Condition 1* is clear. The highest locked cards have ranks among r, q, K, and from stage c on among r, K. These ranks are pairwise not consecutive, as |r - q| ≥ 2 and r, q ≤ 11.
*Free cards.* No Y is ever free: in a good column it lies below f(k), in a bad one below a(k) by 2. Before stage c no W is free, by 2 and 4.
*Who carries?* A highest locked layout card carries only itself. If f(k) is from the stock, the next locked card below it is a(k), of rank q. If f(k) has rank r and q > r, then q ≥ r + 2, and rank r + 1 would have to be filled by a free Y, which does not exist; if q < r or f(k) is a king, the ranks do not fall. So f(k) carries only itself.
*Condition 2.* For a card of rank r: r + 1 = rank of Y, never free, never a highest locked card. For a card of rank q as highest locked card: only before stage c; then no W is free, and rank q + 1 is not among r, q, K. *Condition 3:* no Y is free, so no suit is complete, and a king that carries itself has the rank r + 1 missing below it. ∎

> **Theorem 10.** P(T(r, q)) is the same for all 90 pairs and equals 9.80680883... × 10^-9.

*Proof and formula.* X, Y, q, W are disjoint classes of 16, 8, 8, 8 cards, whatever r and q are. The layout is counted by a polynomial product over the ten columns with exponents (bad columns b; X, Y, q, W), from a list of the allowed columns of 5 and 6 cards. For the stock let x and w be the numbers of X and W still to place. The number of ways to place them so that all b bad columns are served by row c but not by row c - 1, and no W lies in rows 1..c-1, is

    Σ_{i, j} [ Σ_k (-1)^k C(b,k) C((10-k)(c-1), i) C(10-k, j)  -  C(10, j) Σ_k (-1)^k C(b,k) C((10-k)(c-1), i) ]
             × C(10(5-c), x-i-j) × C(10(6-c) - (x-i), w),

where i and j count the X in rows 1..c-1 and in row c. The two inner sums are inclusion-exclusion over the unserved bad columns. The remaining q and other cards fill the free places. All numbers are integers (`blocktemp.py`). ∎

| Lock completed by row | 1 | 2 | 3 | 4 | 5 |
|---|---:|---:|---:|---:|---:|
| Probability for one pair, × 10^-10 | 59.76 | 27.06 | 8.95 | 2.03 | 0.28 |

## 7. The union: a rigorous lower bound

Let A(r) be the union of E(r) and all T(r, q), and A the union of the eleven A(r). A deal in A is lost.

> **Theorem 11.** 1.0365 × 10^-6 ≤ P(A) ≤ 1.1258 × 10^-6. In particular **a uniformly random standard deal cannot be won with probability at least 1.0365 × 10^-6**, more than one in 965,000.

*Proof.* Let S1 be the sum of all 11 + 90 probabilities: S1 = 11 · 2.42557 × 10^-8 + 90 · 9.80681 × 10^-9 = 1.149426 × 10^-6.

*Same r.* E(r) and T(r, q) exclude each other: no bad column, at least one. For T(r, q) and T(r, p) the bad columns and c are the same, since they do not depend on q. The probability of both is computed like theorem 10, with the types of both temporary ranks: 2.01845 × 10^-10 if p = q ± 1 (72 pairs of events), 3.64818 × 10^-10 otherwise (252). Sum: S2 = 1.06467 × 10^-7.

*Different r < r'.* A(r') requires all eight cards of rank r' + 1 in the layout. This rank is not r, r + 1 or K. Given the places of X, Y, q and W, the other 64 cards are in uniformly random order. So the probability that T(r, q) holds and eight given cards of the rest lie in the layout is found by weighting each layout with C(n, 8)/C(64, 8), n being the number of its places for the rest. If r' + 1 is q or q + 1, the count with all eight q or W in the layout is used; for E(r) the same with 80 other cards. Summed over all r < r' and q, the overlaps are at most 6.4131 × 10^-9.

By Bonferroni's inequality P(A) ≥ S1 - S2 - 6.4131 × 10^-9 = 1.0365 × 10^-6. For the upper bound, P(A) ≤ Σ P(A(r)), and for n events the union has probability at most S1 - (2/n) S2. For each r there are at most nine events T(r, q), so P(A) ≤ S1 - (2/9) S2 = 1.1258 × 10^-6. ∎

*Numerical note.* S1 and the last overlap are computed with integers only. S2 is a sum of products of non-negative numbers in double precision, with relative error below 10^-9 (`blockunion.py`).

**What is not covered.** Locks that need two or more temporary ranks, cards of rank r + 1 or q + 1 that arrive from the stock and are covered later, and two blocked ranks. An exact count of all deals with a certificate is not known, nor a useful upper bound for their probability.

## 8. Comparison with a sample

*Empirical, separate from the theorems.* A screen of a billion pseudo-random deals with the order rule found 3,338 with a certificate (`reports/order-screen/`).

| | Expected in a billion, exactly computed | Seen |
|---|---:|---:|
| E(r) for some r | 266.8 | 281 |
| Pairs (deal, (r, q)) with T(r, q) | 882.6 | 914 |
| Deals in A | 1,036.5 to 1,125.8 | 1,110 |

- All agree within about one standard deviation. By completion row the 914 split into 533, 251, 98, 28, 4 against 537.9, 243.5, 80.5, 18.3, 2.5. Rows 3 to 5 together are 130 against 101, more than two standard deviations. We looked at this only after seeing the numbers. A further test of the formula for exactly these rows showed no error, so we take it for chance.
- So A explains a third of the losses this argument can find. The empirical rate of all of them is 3.34 per million (95% interval 3.23 to 3.45), an estimate, not a theorem.

## 9. Related work

- **Klondike, blocking sets.** J. de Ruiter, *Counting classes of Klondike Solitaire configurations* (Leiden, Internal Report 2012-9), counts unplayable Klondike deals exactly by dynamic programming (0.2500186%). It also counts deals blocked by "primitive blocking sets", with inclusion-exclusion. N. Dang, I. Gent, P. Nightingale, F. Ulrich-Oltean and J. Waller, *Constraint Models for Relaxed Klondike Variants* (ModRef 2024), define a blocking set as a set of cards none of which can move before another one has. They give each card a stage of its first move, and use relaxed rules in which blocking sets decide winnability. **The idea of a blocking set, exact counting of blocked deals and move stages for cards are therefore not new.** Our certificates are of the same kind, for the rules of Spider; the name was chosen before we knew these texts.
- **Certificates of unsolvability in planning.** S. Eriksson, G. Röger and M. Helmert study inductive sets of states as certificates. The labellings here describe such a set (search summary only).
- **Winnability.** C. Blake and I. Gent, *The Winnability of Klondike Solitaire and Many Other Patience Games*: 10,000 Spider deals, none proved unwinnable.
- **Complexity.** J. Stern, *Spider Solitaire is NP-Complete* (arXiv:1110.1052).
- *Not found:* rank sets of blocking certificates, their order structure, or exact probabilities for Spider. This was a handful of web searches, not a review of the literature.

## 10. What is proved, and how

| Statement | Written proof | Computer part | Independent check |
|---|---|---|---|
| Prop. 1, independent sets | complete | none | 3,338 certificates |
| Th. 1, soundness | complete | none | 2,900 certified small deals per test run, 1.2 million once: complete play finds no event |
| Th. 2, realization, 596 sets | complete | none | 8,633 sets in generalized games and all 596 built |
| Obstructions for L < 2C - 1 | - | **listing of all deals** of two small games | - |
| Th. 3, six ranks necessary | complete | the deal was found by computer; checking it is elementary | program over all 609 sets |
| Lemma 1, Th. 4, 5, 7 | complete | none | all certificates of 40 tiny deals listed; 8,000 maxima |
| Th. 6, order rule | complete, relies on the description of the program | none | 16,000 altered losses, 6,584 condemned: no difference |
| Th. 8, 10, probabilities | complete | **exact integer evaluation** | listing of small decks, 12 cases |
| Th. 9 | complete | none | 914 certificates |
| Th. 11, union | complete | **evaluation**, one part in floating point | small decks; the sample above |

Tests: `tests/test_gblocking.py`, `tests/test_blocking.py`, `tests/test_order.py`.

**Conjectures.** (C1) Theorem 2 holds without C ≥ 2m. (C2) For fixed U, m and C, and large enough R, the condition L ≥ C is enough. Both are suggested by small cases only.

**Open questions.**
1. Necessary and sufficient conditions for realization when C ≤ L < 2C - 1.
2. The exact probability that a deal has a certificate, or its order of magnitude from above by proof.
3. Exact counts with two temporary ranks, or with covered cards from the stock.
4. The typical number of ranks: why does one blocked rank suffice in 97% of the observed cases? Theorem 2 only shows that more are possible.
5. A comparable certificate for play after the first empty column.
6. The complexity of finding a *smallest* certificate. The greatest one is found in polynomial time.
