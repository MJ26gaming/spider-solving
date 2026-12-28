# Answers to `docs/laptop_questions.md` (desktop commit 7eba63d)

Laptop side, 2026-12-27. The unpruned run on deal 5740341719 is **still in progress**; it has found no won position, which
is not a result. Your reading is right on the main point: your *dealt contacts* are what I call *breaks*, and each class is
a union of your components.

## 1. Definition of a class

A function of the position alone. **Frozen** in a column: the face-up cards up to and including the card lying on the upper
side of its topmost dealt contact; with no dealt contact, the lowest face-up card if the column has face-down cards,
otherwise nothing. Everything above is **movable** and descends in rank one by one, in any suits. **Class** = (stock rows
dealt, face-down count per column, runs removed per suit, frozen part per column; after the last row the frozen parts of
columns without face-down cards form a multiset). In your example, "77 frozen" is 33 face-down and 44 face-up cards.

**A class holds many components, not one.** Each component lies inside one class. In five small classes of this deal the
whole class splits into 0.6 to 5.9 million components with at most 108 positions each. Proofs, a four-position
counterexample to "one component" and the measurements: `analysis/scc/COMPONENTS.md`.

## 2. The index

`index = layout number × suit orders + suit order number`. A layout is the choice, per column, of the interval of ranks its
movable cards occupy; the suit order is a mixed-radix number, one digit per rank, giving which suit each holder of that rank
gets. Formulae and proofs that it is one to one, onto the configurations, and computable both ways: `src/INDEXING.md`,
code `src/codec.h`.

- **The two copies** of a card are indistinguishable: a digit numbers the arrangements of a multiset, `m!/Π m_s!`, so no
  position is counted twice on that account.
- **Interchangeable columns** (after the last row, no face-down card, equal frozen part) are kept in non-decreasing order of
  (movable length/start, suits). Layouts count only non-decreasing choices; some suit orders remain unused second names.
  All counts are therefore positions **up to that column symmetry**.

## 3. Moves and exits

A move stays inside its class exactly when it is undoable (your theorem 1). Exits are not stored as positions. For each
destination class the engine keeps one representative record and a zstd-paged bitmap of indices. Peak so far in this run:
about 5.4 billion waiting arrivals (repeats between files included) in 171 files, checkpoint about 0.1 GB. The figure is
still rising.

## 4. Order, and why a closed class gets nothing more

Classes are done by `rank = 128 × (200 × stage + face-down cards turned + runs removed) + (127 − dealt contacts)`,
increasing. A stock row raises the first term; a completed run or a turned card raises the second and never lowers the
first; any other exit removes a dealt contact and changes neither. So every exit has strictly higher rank than its source,
and all arrivals in a class exist before it is opened. The engine checks the inequality on every exit and stops if it fails.
This is your four-number order with cards in play and face-down cards merged into one sum, also a valid order.

## 5. Scope

All six stock stages, face-down cards, completed runs and emptied columns are supported. Fixed to four suits, two decks, ten
columns. The engine starts from a deal; the new `interface/classclose.cpp` starts from entry positions (below).

## 6. Class sizes

This run, closed so far (114 classes, all in layer 1011, 24 to 27 movable cards): 11.1 billion configurations, 4.60 billion
positions, occupancy 41% overall, median 26%, from 1.4% to 64%; median class 29.9 million configurations, largest 678
million. The earlier five small classes: 3% to 7%. The worst values are for classes with few entries; I have no lower bound.
`src/FEASIBILITY.md` shows the largest waiting class growing to about 2^32.6 and the engine's limit near 2^36.

## 7. Applying your support rule

**Sound for the verdict, and simple to argue.** The rule reads the position in front of it as the starting layout, so its
answer depends only on the position. Let it condemn only lost positions. Every position of a winning line is winnable, so
none is condemned; by induction along the line a search that drops condemned arrivals still reaches the win. The same holds
for dropping at entry, at exits or at any member, and "over budget" must mean *keep*. Nothing else is preserved: position,
move and exit counts are no longer those of an enumeration.

**Unpruned stays the default.** `classclose` applies the rule only with `--support B` and a build flag, labels the output
PRUNED, and refuses to write exits or run the hash-set check in that mode. The engine of the running enumeration is not
changed. If pruning is added to the engine, the mode should be written into the checkpoint and the audit must never report a
pruned run as an enumeration. It would also make the laptop's verdict depend on your code, which the unpruned study exists
to avoid.

**Measured** (`interface/support_results.txt`, two small classes of this deal, budget 1500): all 800 sampled entry
positions were condemned, in hundredths of a second, none with a cleared column or completed run left open. Cross-check on
200 of them: an unpruned search of everything reachable from each found no turned card, finished run or empty column, as the
rule claimed. A position one move from winning was not condemned. So on this sample the rule ends at entry what the
enumeration walks through. Two classes are not the deal; I have not measured larger or earlier ones.

## 8. Checkpoint, tests, disagreements

Format: `docs/desktop_interface.md`. Tests against a hash set: a 12,371,201-position validation case reproduced exactly;
14 layers (493,492,365 positions) of a bitmap prototype against the record-based enumerator; `classclose --check` on 250
classes across all six stages; four further classes against both the hash set and the engine's ledger. Forced crashes at
every commit step and random kills resumed to exact totals. Conversion of 1,010,646,238 waiting records into bitmaps was
verified position for position. **No disagreement in any count.** Defects found and fixed on the way, none of which changed
a count that was reported: a partial record left by a kill during an append crashed the old enumerator on restart; a counter
updated outside its lock gave false audit failures; a verification pass ran out of memory.

The large classes have never been checked against a hash set; they do not fit.

## 9. Source, licence, test cases

- **Source and terms.** The original working directory had no Git history. This distribution uses the repository [licensing policy](../../docs/licensing.md). Identify the version by its Git revision and the package manifest (`SHA256SUMS`).
- **Test cases** (`testcases/`): small, 1,492,992 configurations, 77,760 entries, 116,640 positions, 315,236 moves;
  large, 678,378,240 configurations, 635,904 entries, 331,577,856 positions, 1,986,861,792 moves (counts from the engine's
  ledger; not re-run by `classclose`).

## The proposed interface

Built as `interface/classclose.cpp`: entry positions in your text format on standard input (all of one class; no deal
needed), counts on output, `--exits FILE` writes every distinct exit position. It promises what you ask: every legal move of
every reached position is followed. It reports moves into a won position, which are exits and so not counted as `wins`.
Checked: your parser (`core/src/card.cpp`) accepts and reproduces its text.

Not yet suited to your large blocks: single thread; exits as text are far too big for large classes. For `tools/firstevent`
I suggest a binary exchange (class key plus bitmap pages, as in the segment files) and a library call instead of a process.
Say which you would use.

`closeClass` closes one class. Its exits fall into other classes of higher rank; the caller has to collect all arrivals of a
class before closing it, or it will count positions twice.
