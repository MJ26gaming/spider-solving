# A stronger sufficient condition for victory

A mathematical argument written by an AI assistant, tested by programs, **not reviewed by a human mathematician and not formally verified**. No claim of novelty. It contains the finishing theorem (`h5_finishing_theorem.md`) as a special case.

Ruleset `spider4-strict-v1`. Positions are positions reached by legal play; in particular a complete face-up run never lies in a column, because it leaves at once.

> **Theorem.** Suppose the stock is used up, at least one column is empty, and in every column each card has a strictly lower rank than the card directly under it. Then the position can be won.

Gaps in rank, mixed suits and face-down cards are all allowed. The finishing theorem needs gap-free columns and all cards face up.

## Proof

q runs remain, so q cards of each rank remain, and each suit has equally many cards of rank k and k + 1. A *k-run* is a suited sequence k, ..., ace, face up, at the end of a column. Call a column *descending* if it meets the condition.

**Claim C(k), k = 1, ..., 12.** By legal moves we reach a position with descending columns and an empty column in which every card of rank k begins a k-run.

*C(1).* Nothing can lie on an ace in a descending column. So each ace is the last card of its column, and the last card is face up.

*C(k) implies C(k + 1), for k <= 11.* The q k-runs use up all cards of rank at most k. So the card directly on a card of rank k + 1, if there is one, has rank at most k and is the head of a k-run.

(a) *Every k-run onto a card of rank k + 1.* Suppose some k-run does not lie on a card of rank k + 1. It heads its column or lies on a card of higher rank than k + 1. At most q - 1 cards of rank k + 1 then carry a k-run, so one carries nothing. It is the last card of its column, hence face up.
Move the run onto it. Columns stay descending, no empty column is used, and a face-down card may be turned up. The number of such runs falls each time.

(b) *Suits.* Every card of rank k + 1 now carries one k-run. If a card x of suit s carries a run of another suit, then by counting some k-run of suit s lies on a card y of another suit. With the empty column: run of x to the empty column, run of y to x, first run to y. Columns stay descending,
the empty column is empty again, no correct pair was broken. At most q - 1 exchanges.

(c) *Turning up.* If a card of rank k + 1 is still face down, lift its k-run into the empty column. The card turns up. Put the run back.

Now every card of rank k + 1 begins a (k + 1)-run.

*End.* Do (a), (b) and (c) with k = 12. A king that is face up and carries the 12-run of its suit is a complete run and leaves; this may happen during (b) or (c). It takes one king and one 12-run of the same suit, so the counting holds for the rest. A king is the first card of its descending column, so its column becomes empty. All runs leave. ∎

## Corollary for several empty columns

An *inversion* is a card lying directly on a card of equal or lower rank. *Pieces* of a chain (consecutive ranks, any suits) are its suited stretches; a face-down card counts as a piece by itself.

> **Corollary.** Let the stock be used up and e columns be empty. Cut every column above each inversion. Suppose the parts cut off are chains, there are p <= e - 1 of them, and they can be taken off (upper parts of a column first) so that the j-th has at most 2^(e - j) pieces. Then the position can be won.

*Proof.* A chain of m pieces can be carried to an empty column if m <= 2^f, where f counts the other empty columns (induction on f: half of the pieces go to a spare column and back). When the j-th part moves, f = e - j. Afterwards all columns are descending and e - p >= 1 are empty. ∎

**With three empty columns** this covers: no inversion; one inversion whose upper part is a chain of at most 4 pieces; two inversions with chains of at most 4 and then 2 pieces. **With four:** up to three inversions, of at most 8, 4 and 2 pieces.

Three empty columns alone are not enough for any conclusion here. Whether every position with three empty columns and no stock can be won is open; nothing on this page suggests it.

## Tests

`core/include/spider/descend.hpp` carries out the proof; `tools/descend_test.cpp` checks every move with separate rules.

| Test | Positions | Failures |
|---|---:|---:|
| Theorem: random positions of the required form, 1 to 8 runs left, half with gaps, 93% with face-down cards | 2,967,408 | 0 |
| Corollary: random positions where it applies | 4,399,141 | 0 |
| of these with three or more empty columns and an inversion | 3,109,375 | 0 |

Two programming errors were found by these tests (a card turned up too early, a face-down king forgotten). A third set of failures came from generated positions with a complete run buried in a column. They cannot arise in play; the condition "reached by legal play" is stated above for that reason.

## Usefulness

Measured on 2,000 winning lines of the primary study (cards left when the condition first holds; 10th, 50th, 90th percentile):

| Condition | Cards left |
|---|---|
| Finishing theorem | 13 / 26 / 39 |
| Descending theorem | 13 / 26 / 39 |
| **Corollary with inversions** | **26 / 39 / 52** |
| Greedy program for the old theorem | 52 / 65 / 78 |
| Greedy program for the new theorem | 52 / 65 / 78 |

The corollary is a static test that holds about one run earlier than either theorem. The greedy programs gain nothing measurable. Neither E3 position of `reports/open72/e3/` satisfies the static conditions; they were won by search.
