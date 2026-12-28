# Can the configuration space be reduced before enumeration?

2026-12-27. **No reduction described here is used in any run or proof.** Labels: *counts* = preserves exact enumeration counts;
*verdict* = preserves only whether a win exists.

## Shape theorem (counts)

*The class-preserving moves of a class do not look at the suits of frozen cards.*

A class-preserving move lifts movable cards only (lifting the lowest frozen card destroys a break or turns a card). The
destination test uses the rank of the top card. The run test uses the suits of the lifted, movable cards. Frozen suits
matter only to whether a run is completed.

So take two classes with, column by column, the same anchor rank (or none), the same answer to "can this column become
empty", the same ties between interchangeable columns, the same movable multiset up to one permutation of the four suits,
and no possible completion in either. After matching the columns and relabelling suits, their class-preserving move graphs
are the same graph. ∎

Seen in the data (`analysis/scc/shape_results.txt`): seven classes of 1,492,992 configurations have the identical partition
of their index space into components, with differing frozen suits. Their reached sets differ (116,640 or 87,472 positions),
because entry positions and exits do depend on the history and on frozen suits.

**Use:** a component labelling could be computed once per shape and shared. It saves only the walking inside a class; every
reached position's exits must still be generated, and the labels need 4 bytes per configuration. Not worth building for the
large classes, where labels would cost 32 times the bitmap.

## The other candidates

| Candidate | Finding | Kind |
|---|---|---|
| Suit permutation of the whole residual problem | A rule symmetry only if it also leaves the face-down cards and the stock unchanged. Within one deal that is rarely the case; not searched for | counts |
| The two copies of a card | Already merged by the multiset digits | counts, in use |
| Columns after the last row | Already merged when frozen parts are equal | counts, in use |
| Other interchangeable groups of movable cards | Swapping two groups between columns gives a different position in general; no further symmetry found | - |
| Invariants coupling layout and suit order | None found. In five small classes every unreached position lies in a component with no entry, so which ones are unreached depends on history | - |
| Tighter canonical index | Only the second names of tied columns are redundant: 0 in most classes, 3.6% in one measured class | counts |
| Contract each component to one node | Preserves the verdict (all positions of a component win or lose together) but the component must still be walked to find its exits | verdict |
| Desktop support rule | Condemns whole components at entry; sound if the rule is; see `docs/answers_to_desktop.md` question 7 | verdict |

**Conclusion.** The suit-order dimension has no exact shortcut that I found. The effective ways to shrink work are
verdict-only (certificates), which the unpruned study deliberately does not use.

## Before any of these enters a proof

A written argument as above, and a differential test against the unreduced engine with identical counts (for verdict-only
reductions: identical verdicts on games with and without wins).
