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
