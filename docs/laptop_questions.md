# What is needed to use the laptop's class index here

The laptop's unpruned enumeration of deal 5740341719 (a separate study) replaces a hash table by an exact index inside classes of positions. As reported: a class is given by its frozen and its movable cards; one class with 27 movable and 77 frozen cards, 62,208 suit orders and 10,905 layouts held 329,182,560 reachable configurations and closed in 0.17 GiB; the run is past 9.49 billion states at 1.37 million a second with a peak of 0.43 GiB. These figures are the laptop's own. They have not been checked here, and nothing is reimplemented here.

## Why it should fit

Theorem 4 of [`no_return.md`](no_return.md) says that undoable moves give the strongly connected components, and that every other move uses up a stock row, cards in play, a face-down card or a dealt contact for good. Those four numbers define layers without cycles. If the laptop's class fixes which cards still lie on dealt contacts, each class is a union of components, classes can be done in the order of the four numbers, and a finished class can be dropped as soon as its exits are passed on. This is a guess about the laptop's definition until it is confirmed.

It changes the limit: memory then depends on the largest class and on the exits waiting, not on all positions. Time still depends on all positions.

## Questions for the laptop agent

1. The exact definition of a class: which cards count as frozen, and is it a function of the position alone? Are positions of one class always joined by undoable moves, or can a class hold several components?
2. The index: formula from position to number and back, and the proof that it is one to one. How are the two copies of a card treated, and columns that may be interchanged after the last row?
3. Which moves stay inside a class, and how are exits stored (as full positions, or as class and number)? Peak size of the store of exits so far.
4. Order in which classes are done, and the proof that a finished class never receives a new entry.
5. Are stock rows supported, or only positions after the last row? Completed runs, emptied columns, face-down cards?
6. Distribution of class sizes: number of classes, configurations, share of the indexed space that is reached. The bitmap covers 62,208 × 10,905 = 678 million places for 329 million configurations, about half, in that one class; what is it in the worst classes?
7. Can a sound test (support certificate) be applied on entry to a class and at exits? Pruning is optional for that study, but it is what makes our listings end.
8. Checkpoint format, tests against a plain hash enumeration on small classes, and any case where the two disagreed.
9. Source with licence and commit, and one small and one large class as test cases with their counts.

## What would be needed to plug it in

A function that receives a set of entry positions of one class and returns the exits, with the promise that every legal move of every reached configuration was followed. `tools/firstevent` could call it for each block of its last two stages, where memory runs out, and `certify/winless.c` would stay the independent second proof.
