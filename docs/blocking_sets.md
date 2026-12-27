# Blocking sets: why some deals are lost from the start

Written by an AI assistant, tested by programs, **not reviewed by a mathematician**. No claim of novelty. Continued in `blocking_ranks.md` (which ranks can occur, exact probability). Ruleset `spider4-strict-v1`.
This is the order rule (`proofs.md`) turned round: instead of listing everything that might move, it names a few cards that never can.

## The idea

A king moves only to an empty column. So as long as no column has been emptied, everything under a king is locked.
A 2 needs an open 3. If every 3 lies under a king or under a 2, no 2 can move, and then no 3 is ever uncovered. The two ranks lock each other. If every column holds such a card, no column is ever emptied and the lock never opens.

## Definitions

Stage s: s stock rows are dealt, s = 0..5. The *pile* of a column at stage s is its layout cards and its stock cards up to row s, bottom first.
A **certificate** gives every card x a number t(x) in 0..6. Card x is *locked* at stage s if t(x) > s, otherwise *free*. (6: locked for ever. 0: no claim.) Let w(k, s) be the last locked card of the pile of column k at stage s.

For a *locked* pile card z, at or below w = w(k, s), say that z *can carry* w if every two **neighbouring locked** cards y on v of the pile, from z up to w, satisfy: y is a stock card, both have the same suit, v has the higher rank, and for every rank strictly between them a free dealt card of that suit exists.
(z = w carries itself. A layout card never leaves together with the layout card under it, because that one is face down until then.)

**Conditions**, for every stage s:

1. In every column some layout card is locked.
2. For every column k and every z that can carry w(k, s): z is a king, or no free dealt card has rank(z) + 1 and no w(m, s) with m ≠ k has it.
3. For no suit is there a free dealt card of every rank. And if a king can carry w(k, s), then for some rank below that of w(k, s) no free dealt card of that suit exists.

> **Theorem (blocking sets).** If a certificate satisfies 1 to 3, then no column can ever be emptied and no run completed. The deal cannot be won.

## Proof

Suppose the opposite, and take the first moment at which (i) a card moves that is locked at the current stage, or (ii) a column becomes empty, or (iii) a run is completed. Before it every locked card lies where it was dealt. (Free cards between locked ones may have left before a later row was dealt.) No column has been empty, so no king has moved.

*(ii)* The column loses a locked layout card (condition 1), by a move or in a completed run. So (i) or (iii) happens as well.

*(i)* The unit moved contains a locked card of some column k, hence also w = w(k, s) above it. Let z be the lowest **locked** card of the unit that belongs to column k's pile; other locked cards cannot be in it, since they lie in their own columns. The unit is face up, of one suit, and falls by one rank from card to card. So the locked cards from z to w have one suit and falling ranks. None of them is a layout card with another locked layout card under it in the unit, because that one is face down until the upper one leaves. Whatever lies between two neighbouring locked cards is free and dealt, and has the ranks between them. Hence z can carry w.

- If z is not the first card of the unit, the card directly under z in the unit is not locked. It is free and has rank(z) + 1. In particular z is no king. This contradicts condition 2.
- If z is the first card, it needs a destination. No column is empty, so z is no king and the destination is an open card of rank(z) + 1 in another column m. If that card is free, condition 2 is violated. If it is locked, it lies in its place with nothing on it, so it is w(m, s), and condition 2 is violated again.

*(iii)* If the run contains no locked card, all its cards are free and dealt, against condition 3. Otherwise it contains w = w(k, s) of its column. Let z be its lowest locked card; as before z can carry w. If z is not the king of the run, the card under it is free with rank(z) + 1, against condition 2. If z is the king, the cards of the run above w are free and have all ranks below that of w, against condition 3. ∎

Cards dealt with a new stock row are treated at the new stage: the numbers t only ever let locks open when a row is dealt.

## Finding and checking a certificate

`python/spiderlab/blocking.py` starts with everything locked and opens whatever violates a condition, row by row. `valid` checks the conditions as stated. `python -m spiderlab.blocking DECK` prints the argument for a person.

| Test | Result |
|---|---|
| 3,338 losses of the billion-deal screen | certificate found and checked for all |
| 30,000 random deals | a certificate exists exactly when the order rule condemns the deal (none did) |
| 147 won deals that beams had missed | no certificate |

That the order rule and the certificates always agree is now proved: `blocking_theory.md`, theorem 6.

## Correction, 2026-12-27

The first version of this page defined *can carry* with neighbouring **pile** cards. **With that definition the theorem is false.** The proof overlooked that a free card may leave before a stock row is dealt; the new card then lands on the card below it and can form a unit with it. The error came to light while the equivalence with the order rule was being proved.

- *Example* (4 ranks, one suit, two copies, two columns, two rows): columns 4 1 | 3 1 and 4 2 | 3 2. The old conditions accept a certificate in which only the first ace is free from the start. But 1 moves onto 2, the row brings 3 onto 4, and 4 3 is a unit.
- In small games, where all play can be listed, the old definition wrongly condemned thousands of random deals, the corrected one none of about 1.2 million certified ones (`tests/test_gblocking.py` repeats a part).
- **No deal of this project changes its class.** The losses rest on the order rule and on complete listings, which never used this definition. All 3,338 deals also have a certificate in the corrected sense. 20 of their greatest certificates changed, and 82 of the shortened ones had been invalid. The derived files were made again.

## Families

In the last stage each column ends, among its locked cards, in a king or in a card of a *blocked* rank r: every card of rank r + 1 is locked under one of these cards. The 3,338 deals (`reports/order-screen/families.csv`, `tools/lossfamilies.py`):

| Blocked ranks at the end | Deals | Share |
|---|---:|---:|
| one | 3,199 | 95.8% |
| two | 136 | 4.1% |
| three or four | 3 | 0.1% |

- **One blocked rank** is the lock described above: rank r, rank r + 1 and the kings. In 281 of these deals the lock holds from the first position on without other cards. In 2,918 it also needs *temporary* locks: cards of other ranks hold a column or cover a card of rank r + 1 until a stock row brings the final one.
- The blocked rank is spread evenly over ace to jack (270 to 334 deals each). A queen can never be the only blocked rank: a column ending in a king would offer the queens a place, so all ten columns would have to end in one of the eight queens.
- Most deals have four to six columns that end in a king.

This describes the deals this rule can see. Other lost deals exist, for instance those found by listing all play.

## Example: deal 266265

Blocked rank 2. After the first stock row:

- six columns end in a king among their locked cards, four in a 2;
- all eight 3s lie under one of these: 3h under Kd, 3h under Ks, 3s under Kc, 3d under Kc, 3c under Kc, 3d under 2s, 3s under 2s, 3c under 2c;
- so no 2 finds an open 3, and no king an empty column. Before the first stock row, column 0 is held by the 8 of diamonds and column 2 by the 8 of spades: both nines in the layout are covered.

The full text is `reports/open72/blocking_266265.txt`.
