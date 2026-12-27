# Exact search after the first empty column

What was built, what it settled, what was not tried.

## Why this is hard

Up to the first empty column or completed run, stuck positions can be dropped soundly and many deals close. After it, a cleared column lets suited runs move back and forth, and full listings explode: for 5026302736 single groups of 64
starting positions after the last stock row exceed 28 million positions, past the 14 GiB given to the check.

## Methods used

| Method | Sound because | Result |
|---|---|---|
| Listing to the first event, stage by stage | stock rows cannot be undone, so each stage is a separate component boundary; full positions are compared | 8 research deals |
| Column symmetry after the last stock row | columns are interchangeable once no row can be dealt; before that they are not, and are never sorted | used in every listing |
| **Support rule**: forget where moved cards are | every real line has an image in the abstract game (`proofs.md`) | the natural losses below |
| Reversible moves contracted | rearranging moved cards does not change the abstract state at all, so whole classes of reversible moves become one state; the only steps left are irreversible (freeing cards, dealing, completing a run), hence no cycles | same rule |
| Structural rule inside the support rule | before the first event it bounds everything that can ever move | 459237 closes after 18 states |
| Two-stage proof: listing to the last stock row, support rule after it | composition of the two | natural deals that reach an empty column yet are lost |
| Layered search in 88-bit lossless states | states ordered by irreversible progress, so finished layers are freed | up to 450 million states in memory, still not enough for the six hardest candidates |

## Strongly connected components

Every deal, every completed run and every card turned up is irreversible, so strongly connected components lie inside classes of equal progress. The support rule uses a coarser but sound version of this: its state changes only on irreversible steps.
Computing exact components of the real game was not done; it needs the full listing that is the bottleneck.

## Not tried

SAT, SMT, constraint programming, symbolic (decision-diagram) search and disk-based enumeration were considered and not implemented, so nothing is known here about how they would do. Reasons for the order chosen:
winning lines take 100 to 200 moves over 104 cards, so a bounded-length encoding could not prove a loss without a bound on the length, and none is known that is small enough to help.
The abstract game, by contrast, has a bounded number of steps and would suit such solvers. That is the most promising next experiment.

Published results on single-deck patiences reach near-complete classification with streamlined search plus dominance rules; see `literature.md`.
