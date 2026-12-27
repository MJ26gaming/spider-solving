# What counts as a proof of unwinnability

## Structural certificate

Let an *event* be the first time any column becomes empty or any suit run is completed. Before the first event every
move puts a card on another card exactly one rank higher. We compute a set `M` that contains every card that can leave
its original stack position before an event. For stock stage s = 0..5, with stage-s stacks (original column plus the first s
stock cards on it), repeat until nothing changes:

- *Reachable destinations*: every card in `M` (it might be anywhere), and every card whose stack-mates above it are all in `M`.
- A card `x` can start a move if the cards above it that are not in `M` could lie on it as one suited run. Such a card was
  never moved, so if it was dealt in the tableau it still lies on the card it was dealt on, which must be the next higher of its suit.
  If it is a stock card, missing ranks between it and the next unmoved card below may be filled by cards of `M` of that suit.
  If a reachable destination of rank `x + 1` exists, `x` and everything above it join `M`.

`M` persists from stage to stage. Each rule only ever ignores constraints (who occupies which destination, covering by stock
cards, ordering), so by induction on moves `M` contains every card that really can move before an event. An event is
*possible* at stage s if some column's whole stack is in `M`, or if for some king the unmoved cards above it could form one
suited run on it, as above, and every other lower rank of that suit is in `M`. If no event is possible at any stage, no run is ever
completed, so the deal cannot be won.

The certificate is the set `M`. It is found in C++ (`core/src/structural.cpp`) and recomputed by a separately written naive
Python version (`verify.py:structural_loss`). plspider game 1748 is proven unwinnable this way.
The test is one-sided: failing it says nothing.

The same argument applies to any position, not only the initial deal, reading "dealt in the tableau" as "now lying in the column".

Validation: no published win among plspider's 31,998 games is contradicted; 2,075 reduced games condemned by the Python version were
all confirmed lost by brute force.

## Order rule

`python/spiderlab/ordercheck.py`; in C++ the optional last argument of `Support` in `core/include/spider/support.hpp`. It sharpens the structural certificate and the support certificate.

The structural certificate lets unmoved tableau cards leave together if they form a suited stretch. For face-down cards that is too generous.

**Lemma.** Let z be a card that is face down now, and let y be the card lying directly on it now. No move ever lifts z together with y while y is still unmoved.
*Proof.* A move lifts face-up cards only. A face-down card turns up only when it becomes the last card of its column, so y has left it before z is turned up. After that y counts as moved. ∎

So the unmoved cards that leave in one unit contain at most one card that was face down at the start, and then no unmoved tableau card above it. In the first position only the last card of each column is face up, so tableau cards leave **one at a time**.
If y comes back onto z, it does so as a moved card, and the certificate already gives moved cards full freedom. The induction of the structural certificate therefore goes through with this restriction: M still contains every card that can move before an event. The same holds for the support certificate, step 2 and 3, also after events.

**Deal 266265 of the primary study is lost by this rule**, applied to its first position only. `reports/open72/order_266265.txt` lists every card that might ever move. The core of it: every 3 stays covered, or face down, at every stage, so no 2 can ever move; kings never move before an event. Each column keeps at least one card, and no king can collect its suit, because no 2 is free.

**Tests.**

| Test | Size | Errors |
|---|---:|---:|
| First positions of both studies: a won deal condemned | 2,000,000 deals | 0 |
| Positions on winning lines: condemned | 2,682,378 (15,000 lines) | 0 |
| Small games solved completely: "cannot be won" or "no event possible" claimed wrongly | 25.3 million positions | 0 |

In the two million first positions the rule condemns seven deals, the structural certificate six; the seventh is 266265. In the small games it condemns 74,518 positions beyond the support certificate, 0.3% of all.

## Capacity certificate

Refines the above by counting. Before the first event every moved card rests on its own card of the next rank, so at any time the
number of moved cards of rank r is at most the number of exposed cards of rank r + 1. A state of the abstraction is: which cards of each
column, and which dealt stock cards, have never moved, plus the stage. Transitions are a stock deal, or moving the top unmoved group of a
column, allowed if the count still holds and if cards lying on the group's lowest card had somewhere else to go. Every real line of play up to the
first event maps to a path of the abstraction, so if its closure contains no possible event the position is lost.

## Chain certificate

Refines the capacity rule by remembering which moved cards lie buried. `core/include/spider/chain.hpp`.

**Claim.** If the closure of the abstraction below holds no possible event, no column can be emptied and no run completed from the position.

**Setting.** Consider play before the first event. Call a card *unmoved* if it still lies where it was at the start or where the stock put it. A moved card always lies
on a card exactly one rank higher. So in each column the cards above the lowest unmoved block split into segments: a *base* (the top unmoved tableau
card, or an unmoved stock card) followed by a chain of moved cards with ranks R-1, R-2, ... for a base of rank R. A stock card that lands on rank + 1 may be counted as moved or unmoved.
Only the last segment of a column can change. The others are *frozen* until every stock card above them has moved.

**Abstract state.** Stage; unmoved cards per column; length of every frozen chain. The ranks in the active chains follow by subtraction. Suits and
positions inside active chains are forgotten.

**Transitions.**

1. *Deal.* All active chains freeze under the new cards. Every split of the active moved cards into chains on the ten active bases is generated, so the true one is among them.
2. *A stock base x of rank r leaves.* Let a(r), b(r) be the numbers of active moved cards and active bases of rank r. Active chains can offer a place for x only if a(r) + 1 <= a(r+1) + b(r+1),
   because every active moved card of rank r uses up one active card of rank r + 1. The load on x (rank r-1) must be elsewhere, a(r-1) <= a(r) + b(r) - 1, or travel, which
   requires a moved card of rank r-1 and the suit of x. Alternatively x already lies on a card of rank r + 1 at the end of the chain below; it then simply counts as moved. The chain below becomes active.
3. *A suited group of unmoved tableau cards leaves*, under the same conditions, the first for its highest and the second for its lowest card.

**Why it is sound.** Each real move either rearranges active moved cards, which leaves the abstract state unchanged, or is one of the transitions, and each condition is implied by the
real position before the move. By induction every real line up to the first event has an abstract image. An event needs a column whose last unmoved group leaves, or a king that receives its
run; both are tested with necessary conditions only, and either one ends the attempt without a conclusion. Kings never move before the first event.

**Status.** Written argument, not machine-checked. Every position of 9,551 completely decided small games (44.4M positions) was compared with backward reachability: 6.40M condemned, 62,943 of them by
this rule alone, none wrongly. A further 5,808 games were too large and are excluded. No position on 20,279 winning lines is condemned. Mutation tests: `audit/mutate.py chain`.

**Strength.** As a bound it is stronger: run with only k stock rows, it proves that no event happens before deal k + 1. On all 999,831 first-run wins of the primary study this bound (3,000 states) never exceeds the
stage at which the winning line really opened a column; it is above zero in 251,987 of them.

As a loss proof it condemns no initial deal among 1,000,000 random ones beyond the structural losses (491,985 of these hit the limit of 3,000 abstract states and are undecided).

## Hybrid search (`--algo proof`)

Exhaustive search that does not expand positions condemned by either certificate. In tests on reduced games (four and five ranks, up to two stock
deals) it always agreed with unpruned search. It has not yet closed any full-size deal that the structural certificate alone cannot.

## Enumeration to the first event

`tools/enumerate.cpp`; independent checker `python/spiderlab/checkloss.py`.

**Claim.** Let E be the set of positions reachable by legal play without passing an event. If no legal move from E causes an event, no event is ever possible, so no run is ever completed and
the deal is lost. A win needs eight runs, and the first of them would itself be an event, so winning "during" the move that first empties a column is covered: that move is the event.
Automatic removal of a run is part of the move that completes it, also inside a stock deal; both programs test for it after every card of a deal.

**Method.** Walk E one stock stage at a time, generating every legal move. Drop a position only if the structural rule proves that no event can follow it; its successors then cannot matter either.
Kept positions are compared byte for byte. The capacity and chain rules are not used in the recorded proofs, so these rest on one written lemma (the structural rule applied to a position) plus plain enumeration.

**Why it succeeds where earlier attempts failed.** Two things explode: positions within a stage, and stages. In a deal that is really lost by lack of a column, the stock rows kill
almost every branch: in 813942 only 975, 1,047, 5,004, 972 and finally 0 positions survive the five deals. A search that is not told this wanders through tens of millions of doomed positions.

**What it cannot do.** It says nothing about deals where some line does empty a column and still loses. That needs an argument about play after the first event.

**Status.** The checker shares no code with the C++ programs: own parser, move generator, position set, order of search and version of the structural rule. It confirms every loss listed in
`reports/phase3/`. Controls: `tests/test_python.py` and the phase report.

## Exhaustive search

`--algo exact` explores every legal move, stores full 128-byte states and compares them byte for byte. The only reduction is
sorting columns once the stock is exhausted, when column identity no longer matters. If the search closes without a win the
deal is unwinnable. Independent evidence is a second enumeration with the reference engine (`spider exhaust`), which
uses a different representation, move generator and state set.

## Four different statements

Keep these apart; each arrow is used somewhere and holds, and none of the converses does.

| | Statement about a position P |
|---|---|
| (a) | no line from P ever empties a column |
| (b) | no line from P ever completes a suited run |
| (c) | no line from P ever does either ("no event") |
| (d) | no line from P wins |

- (c) is (a) and (b) together, by definition.
- (b) implies (d): a win completes eight runs. (c) implies (b), so (c) implies (d).
- **(a) alone implies (d) as well**, for a different reason: a win leaves all columns empty.
- (d) implies none of the others. The constructed deals below reach four empty columns and two runs and are lost.
- The structural, capacity and chain rules and the enumeration to the first event prove (c). The support rule and `closure` prove (d) only. Reports must say which.
- All are statements about every line from P. That some reachable position is lost says nothing about the deal: any winnable deal has lost positions.

"No column can be emptied" is therefore proven for the eight research losses, and it is what the methods were able to look for. It is not evidence that all losses are of this kind.

## Support certificate

`core/include/spider/support.hpp`. Works on any position, with or without empty columns, and proves (d).

**Setting.** Call a card *unmoved* if no player move has ever moved it: it lies in its root column, or where its stock row put it. Unmoved cards of a column leave from the top down, since a move takes everything above
the lowest card moved. All other cards still in play are *moved*.

**Law.** In every position reached, each moved card lies on a card of the next rank or on a floor (the bottom place of a column whose bottom root card has left), and each such place carries at most one card.
Later stock rows may cover a moved card but do not lift it. A stock card never lies on a floor, because a row is dealt only onto occupied columns.

**Abstract state.** Unmoved root cards per column, unmoved stock cards per column, rows dealt, runs completed per suit. Let A(r) be the number of moved cards of rank r, U(r) the number of unmoved cards of rank r that can carry
a moved card (the last unmoved root card of a column, and every unmoved stock card), E the number of floors. The law forces

    sum over r of max(0, A(r) - A(r+1) - U(r+1)) <= E      (kings need a floor each).

**Steps.** For each kind of real step the abstraction allows it whenever these necessary conditions hold just after it:

1. *Stock row*: at least as many moved cards as floors (no column may be empty).
2. *Unmoved cards leave a column*: let z be the lowest of them. They and the moved cards between and above them form one suited run from z down to some t. Just after the move the card t is open and the place under z is open,
   so the inequality must hold with one place fewer at each. The card under a stock card may be any moved card or the next unmoved one.
3. *A run is completed*: every rank of the suit is moved or among the cards on top of that column, the king too, and the place under the king is open afterwards. A moved king stands on a floor.

Moves that only rearrange moved cards do not change the abstract state. Every real line therefore has an image. If no state with all runs completed can be reached, the position is lost.

**Tests.** Every position of all 8,109,360 deals of seven tiny games (92.6 million positions) and of random larger ones was compared with the truth: no position from which the game can be won was condemned. The rule caught 86 to 99.7% of the lost positions,
a quarter of its catches beyond the structural rule. At full size it is much weaker: it ignores suits in chains of moved cards, and with ten columns there is usually room.

**Two different claims.** That all runs cannot be completed does not say that no column can be emptied. If the abstract search starts with ten occupied columns and meets no cleared column and no completed run, it proves the stronger claim that no event is possible.
The programs count the two apart (`SupportResult::event`, `LOST-NO-EVENT` against `LOST` in `tools/firstevent.cpp`).

**With stock left.** Checked on 1,000 winning lines of the primary study, every position at every stock stage (174,850 positions, 41,762 of them over the work limit of 1,500 states): none condemned (`tools/supportlines.cpp`).

## Listing through events

The listing to the first event cannot prove a deal lost if some column can be emptied. With the order rule the support certificate is strong enough to go further: `tools/firstevent.cpp` with THROUGH=1 follows **all** legal play, through emptied columns and completed runs, stock stage by stock stage.
A position is dropped only if the structural or the support certificate proves that it cannot be won. If nothing is left, every line of play fails and the deal is lost (`LOST`); a won position ends the run with `WIN`; any size limit gives `LIMIT`, which means unknown.

The support certificate is applied to every position directly after the last stock row (or an earlier one), and in the last stage to every position met. That is affordable because its verdict depends only on the abstract state: the unmoved cards of each column and which of them are face down, the stock left, and the runs completed.
`core/include/spider/support_memo.hpp` keeps verdicts under exactly that key, in full, so that nothing rests on a hash value. It also applies the structural certificate in every abstract state in which each column still has an unmoved card of the layout, including states after completed runs: no column is empty there, moved cards have full freedom in the certificate anyway, and if no further event is possible the missing runs stay missing.

**Second program:** `certify/winless.c` does the same from the deck alone. It is written from this page, in C, with its own move generator, relaxed game and tables. It is slightly stricter in one place: two unmoved layout cards that leave together must be neighbours in rank.

**990676 is lost** although a column can be emptied: 87,427 positions (`reports/open72/exact_990676.txt`), confirmed by `winless` (`winless_990676.txt`, 16 of 16 parts).

**Tests.** The memoized verdicts agree with the plain rule and with brute force on 8.2 million positions of small games. `winless -r` called none of 24,097 positions on 134 hard winning lines lost (6,130 were over the work limit).

## Supply rule

`certify/losscheck.c`, option `-s`. The support rule restricted to play before the first event, written a second time in C from this text. No floor exists then, so no king is moved and every moved card of rank r lies on its own card of rank r + 1:

    A(r) <= A(r+1) + U(r+1) - (cards of rank r + 1 known to lie open)      for r = 1..12

The state, the stock step and the step "unmoved cards leave a column" are as above. The rule gives up as soon as a state allows a cleared column or a complete run, so it only ever proves the no-event claim. A state that the structural rule condemns, with all moved cards taken as set free, is not continued.
It allows a proof without listing the last large stage: positions after a stock row that are not in the certificate must be condemned by this rule.
Checked on 59,494 positions of 1,000 winning lines before their first event: none condemned (`tests/supply_positions.py`).

## Dead stock: lost deals that reach every milestone

`python/spiderlab/deadstock.py` holds the lemma, its proof and its checker. If the stock has no ace, no stock row holds two adjacent ranks, no stock card lands on the next card of its suit from the row before, and the first row satisfies one more
condition (c) on suited stretches, then **no move is possible after the first stock row**, so the deal is lost whatever happens before.

A first version of this lemma was wrong. It ignored that a dealt card can land on the next card of its suit and then travel together with it. The milestone search won nine deals it called lost, which is how the error was found. Conditions (b) and (c) repair it.

## A sufficient condition for victory

`core/include/spider/finish.hpp`.

**Theorem.** Let the stock be used up and all cards face up. Suppose every column is a single chain, meaning that each card is one rank below the card under it, in any mix of suits, and at least one column is empty. Then the position can be won.

*Proof.* Let q runs remain, so there are q cards of each rank, and for each suit as many of rank k as of rank k + 1. Claim for k = 1..12: we can reach a position in which every card of rank k is the head of a suited run k, k-1, ..., ace.
For k = 1 there is nothing to do. Suppose it holds for k. Each card of rank k + 1 either carries one of the q runs or is open. A run that is not on such a card heads its column (all columns are chains); the numbers are equal, so an open card of rank
k + 1 exists, and the run moves onto it as one unit. This empties a column, never fills one. Now all q cards of rank k + 1 carry a run. If some card x carries a run of the wrong suit then, because the numbers per suit agree, some run of the
suit of x lies on another card y that it does not match. Three unit moves through the empty column exchange the two runs, after which x is right and no right pair was broken. After at most q - 1 exchanges all agree, which is the claim for k + 1. At k = 12
the runs lie on kings of their suit, and each is complete and leaves. All columns stay chains throughout and the empty column is empty again after every exchange. QED

**Corollary (positions with breaks).** A chain of m suited pieces can be carried to an open card of the next rank if m <= 2^e, and to an empty column if m <= 2^(e-1), with e empty columns. So if repeatedly carrying the last chain of a column
leads to the form of the theorem, the position is won. The program `Finisher::finish` does this greedily; success is a proof with an explicit line, failure means nothing.

**Tests.** 350,000 random positions of the theorem's form: all won by the construction, replayed by the reference engine. Lines completed by the finisher are replayed from the initial deal by the verifier.

A stronger theorem, for strictly descending columns with gaps and face-down cards, is in `descending_theorem.md`.

## What is never a proof

Time-outs, node or memory limits, empty beams, exhausted DFS (its visited table is lossy) and any search using 64-bit
fingerprints. All of these return UNKNOWN.

## Three kinds of evidence

| | Structural | Enumeration to first event | Capacity | Chain | Exhaustive |
|---|---|---|---|---|---|
| Written mathematical argument | yes | yes (short) | yes | yes | not needed |
| Compared with brute force on small games | yes | through the structural rule | yes | yes | reference engine |
| Compared with real wins at full size | no position on 20,279 lines condemned | see phase report | same lines | same lines; its stage bound holds on 999,831 more | |
| Confirmed by an independent program | yes (set M, Python) | yes (Python) | no | no | second enumeration, small cases only |
| Formal, machine-checked proof | no | no | no | no | no |

Not reaching an empty column in a search is none of these. No beam ever opened a column in 7539, 2464, 2309 or validation 1832. All four can open one, and 7539 and 1832 have since been won.
