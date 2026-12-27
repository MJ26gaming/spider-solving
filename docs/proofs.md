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

## Hybrid search (`--algo proof`)

Exhaustive search that does not expand positions condemned by either certificate. In tests on reduced games (four and five ranks, up to two stock
deals) it always agreed with unpruned search. It has not yet closed any full-size deal that the structural certificate alone cannot.

## Exhaustive search

`--algo exact` explores every legal move, stores full 128-byte states and compares them byte for byte. The only reduction is
sorting columns once the stock is exhausted, when column identity no longer matters. If the search closes without a win the
deal is unwinnable. Independent evidence is a second enumeration with the reference engine (`spider exhaust`), which
uses a different representation, move generator and state set.

## What is never a proof

Time-outs, node or memory limits, empty beams, exhausted DFS (its visited table is lossy) and any search using 64-bit
fingerprints. All of these return UNKNOWN.
