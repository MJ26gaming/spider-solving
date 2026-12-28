# Classes and strongly connected components

Laptop side, 2026-12-27. Checks: `reduced.py` (all reachable positions of small games, independent Python) and
`classscc.cpp` (whole index space of small classes of deal 5740341719).

## Definitions

- Position: columns (face-down and face-up cards), stock rows left, suits of removed runs.
- **Break** (the desktop's *dealt contact*): a face-up card lying on a face-up card whose rank is not one higher.
- **Layer**: (stock rows dealt, face-down count of each column, runs removed per suit).
- **Frozen part** of a column: its face-up cards up to and including the card lying on the upper side of the topmost break;
  if there is no break, the lowest face-up card when the column has face-down cards, otherwise nothing.
  Cards above it are **movable**; they descend in rank one by one, in any suits.
- **Class**: (layer, frozen part of every column). After the last deal, columns without face-down cards are taken as a multiset.

## Theorem A (agrees with the desktop theorem, `docs/no_return.md` theorem 4)

*The strongly connected components are the connected components of the single-move-reversible relation.*

Let `Φ = (stock rows dealt, cards removed, face-down cards turned, breaks destroyed)`, compared lexicographically.
A move that deals, completes a run or turns a card raises one of the first three and lowers none earlier. Any other move
takes a run off a column and puts it on a card of the next rank or an empty column, so it creates no break. If the card it
leaves behind is of the next rank, or the column becomes empty, the run can be moved straight back: reversible, and Φ is
unchanged. Otherwise it destroyed a break and Φ rose. So no move lowers Φ, and every irreversible move raises it. A cycle
returns to the same Φ, hence uses only reversible moves. ∎

## 1. "Each class is exactly one component" is FALSE

What is true:

**Theorem B.** *Every component lies inside one class. A class is a disjoint union of components.*
A reversible move keeps the layer and creates or destroys no break, so it cannot touch a frozen part. ∎

Counterexample to the converse (reduced game, 2 suits, ranks 1-4; bottom card first, `|` ends the face-down cards):

    A:  4a|1b    2a|3b 2b 1a    4b|3a
    B:  4a|1b    2a|3b          4b|3a 2b 1a

Same layer, same frozen parts (`3b`, `3a`), so one class. The run `2b 1a` is not suited and cannot move together; `1a` has
nowhere to go; so neither position reaches the other by reversible moves. Both are reachable from the same deal.

In the real deal (whole index space of five small classes):

| Breaks | Positions in class | Components in class | Largest | Reached positions | Reached components |
|---|---|---|---|---|---|
| 29 | 1,119,744 | 589,680 | 36 | 32,760 | 12,924 |
| 29 | 4,478,976 | 1,569,024 | 72 | 280,944 | 96,912 |
| 28 | 5,971,968 | 2,425,728 | 108 | 416,012 | 135,425 |
| 26 | 10,077,696 | 4,105,728 | 12 | 715,392 | 345,600 |
| 28 | 13,436,928 | 5,870,592 | 36 | 870,912 | 358,848 |

These are small, crowded classes. Large classes with empty columns may behave very differently; not measured.

## 2. What distinguishes the components of a class

Exactly the connectivity of its movable cards. No formula for it was found. The components can be identified and indexed
only by computing them: close from one position in a bitmap (1 bit per configuration), or label the whole class
(4 or more bytes per configuration). The class index serves as the coordinate system for both.

## 3. Why configurations are unreached

In all five classes the reached set is exactly the union of the components that have an entry position (checked against an
independent closure). So the unreached configurations are:

| Cause | Count in the five classes |
|---|---|
| Second name of an already-indexed position (column order after the last deal) | 373,248 in one class, 0 in the others |
| Finished run still lying in a column (not a possible position) | 0 |
| Positions in components nothing enters | all the rest (91% to 97% of the positions) |

No invariant beyond these was needed. It follows that **no index restricted to the class alone can be much tighter**: which
components are entered depends on the history, not on the class.

## 4. Exits without enumeration

**Theorem C.** *An exit that neither deals nor completes a run lifts the last frozen card h of its column, together with all
movable cards on it.*
Destroying a break or turning a card means lifting the card that lies on it. That card is h; a lower start would move a
deeper frozen card, which has a non-suited or non-descending contact above it in the frozen part, so it is not a movable run. ∎
(Checked on every such edge of the reduced games.)

So such an exit exists at column f if and only if (i) every movable card of f has the suit of h, and (ii) some other column
is empty or ends in the rank above h. Condition (i) fixes suit digits of the index; condition (ii) depends only on the layout.
A deal exit needs stage < 5 and no empty column: layout only. Completion exits need an ace to arrive on a suited chain:
again fixed suits and a layout condition.

Consequently the exits of a **whole class** are a union of few explicit sets that can be counted and generated without
exploring. The exits of **one component** need to know which members of those sets belong to it; no way to do that without
enumeration was found. Using the whole class instead gives an over-approximation of what is reachable: sound for "lost",
but in practice far too generous.

## 5. Winnability on the condensed graph

Yes. `win(C) = C holds a won position, or some exit of C leads to a winning component`. The graph is acyclic (theorem A),
and the engine's rank `(layer rank, -breaks)` is a topological order. Checked against brute force on every reduced game.

To compute it on the real deal one backward pass over ranks in decreasing order would be needed: in each class, the winning
positions are the closure (within the class) of those with an exit into a winning position. That needs the reached bitmaps,
which the current run discards. It saves nothing for a negative answer: if the forward search finds no won position at all,
every component is losing.

## 6. Membership test for two positions

1. Compare class keys (linear in the cards). Different: different components.
2. Same class: index both, close from the first in a bitmap, test the second's bit. Exact; time and memory proportional to
   the component and `space / 8` bytes. There is no shortcut: equal class keys do not imply one component (section 1).

## Verification

`reduced.py 60`: 313 random deals of eight reduced games (167 larger ones skipped), 2,494,180 positions, 9,217,308 moves,
257,923 components, 106,024 classes of which 22,342 hold several components (up to 1,198). No violation of: theorem A against
Tarjan's algorithm, theorem B, strict rise of Φ on irreversible moves, theorem C, winnability by condensation.
`classscc` on the real deal: no position of another class, no class-preserving move without a reverse (sample), closure equal
to the reached components. A search that finds no counterexample is not a proof; the proofs are the arguments above.

Note on columns: after the last deal the engine identifies positions that differ by the order of face-down-free columns.
That permutation is a symmetry of the rules, so components of the engine's positions are images of components of labelled
positions, and winnability is the same.
