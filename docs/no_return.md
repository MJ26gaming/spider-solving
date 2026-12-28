# The point of no return

Along a legal line of play p₀, p₁, …, pₙ call a position *winnable* if some legal play from it wins, otherwise *lost*. Rules: `spider4-strict-v1`. This is about positions. A lost position says nothing about the deal unless it is p₀.

## Theory

**Monotonicity.** If pₖ is winnable, so is every earlier position. If pₖ is lost, so is every later one.
*Proof.* Play pᵢ … pₖ and then the win from pₖ. The second statement is the first one reversed. ∎

So a line that starts winnable and ends lost has exactly one **decisive move**: the one from the last winnable position to the first lost one. Two kinds of evidence close in on it from both sides:

- L = the last position with a winning continuation in hand (replayed by the verifier),
- U = the first position with a proof of loss (certificate or complete listing).

The decisive move is one of the moves between L and U. Everything strictly between them is **unknown**. If U = L + 1, that move is proved decisive.

Search failure is *not* monotone and proves nothing. A solver may fail at pₖ and win from pₖ₊₁. Subdivision therefore moves L only with a win and U only with a proof. A position where both attempts fail stays unknown, and the next attempt goes elsewhere in the interval.

**Theorem 1 (undoable moves).** Suppose a move takes a run from column a to column b, completes no suit, and leaves column a either empty or with a face-up card on top whose rank is one above the lowest-placed card of the run. Then the position before the move and the position after it are both winnable or both lost.
*Proof.* The run can go back: it is still a movable run in one suit, and its old place accepts it. No card was turned and no suit was removed, so this restores the old position exactly. Each position can thus be reached from the other. ∎

**Corollary 2.** A decisive move is always one of these: a stock row; a move that turns a face-down card; a move that completes a run; a move that lifts cards off a face-up card they were *dealt* on (one that is not of the next rank).
In particular, emptying a column, breaking a same-suit sequence, or putting a movable sequence into an empty column can never be decisive in itself, unless the same move also falls under the list.

**Corollary 3.** Along a line, a result at one end of an undoable move holds at the other end. Only the irreversible moves between L and U remain in question.

`tests/test_undo.cpp` checks theorem 1 on random play: 324,391 moves that meet the condition are all restored exactly by the reverse move, and none of 76,250 other moves can be taken back by a single move.

## Strongly connected components

Draw an arrow from each position to every position one legal move away. Two positions are in the same *strongly connected component* if each can be reached from the other.

**Theorem 4.** (a) All positions of a component are winnable, or all are lost. (b) Two positions are in the same component exactly when a chain of undoable moves (theorem 1) joins them. (c) Every other move leaves its component for good, so the components form a graph without cycles.

*Proof.* (a) If a win exists from Q and Q can be reached from P, a win exists from P. (b), (c) Give each position the four numbers

(stock rows left, cards in play, face-down cards, dealt contacts),

where a *dealt contact* is a face-up card lying on a face-up card whose rank is not one higher. Compare them in this order. An undoable move changes none of them: it deals, removes and turns nothing. The contact it opens, if any, is not a dealt one, and the contact it makes, if any, is with the next rank. Any other move lowers the list: a stock row lowers the first number; otherwise a completed run lowers the second; otherwise turning a card lowers the third; otherwise the move lifts a run off a face-up card that is not of the next rank, which lowers the fourth, since a move never creates a dealt contact. So the list never rises, a move that is not undoable can never be made good, and it leads out of the component. Undoable moves can be reversed, so a chain of them stays inside. ∎

Consequences:

- The question "winnable or lost?" belongs to components, not positions. A **decisive move is an arrow between two components**, and a line of play has at most one.
- One known win or one proof of loss settles every position of the component.
- A component is lost exactly when it holds no won position and all its exits are lost. An exact search needs one verdict per component. Inside, it only needs to find the exits.
- (b) makes components easy to compute: follow undoable moves only.

`tools/components` follows them and checks the four numbers at every move it sees. After the last stock row components are large: of 230 met on 24 winning lines of hard deals, 177 have more than 5,000 positions. Before row 4 the median is 1 to 4.

**Only moves.** Exactly one legal move keeps the win at P if and only if P is winnable and one of these holds:

1. no legal move at P is undoable, and exactly one of the irreversible moves leads to a winnable component;
2. exactly one legal move at P is undoable, and all irreversible moves *from P* lose. The winning exit then leaves from another position of the component.

With two undoable moves there are always two that keep the win. That is a complete description in terms of the exits, not a quick test: deciding which exits are winnable is the original problem.

## Exits of a component, and classes

*Question:* can all irreversible exits of a component be found without visiting each of its positions?

**Frozen and movable.** In each column take the highest card that lies on a face-down card or on a dealt contact, the *anchor*. The anchor and everything under it are *frozen*; a column with neither has no frozen card. All other cards are *movable*: each lies on a card of the next rank or on a floor. The *class* of a position is the set of all arrangements with the same frozen cards, column by column, and the same movable cards, without a finished run on the table.

**Theorem 5.** An undoable move never moves a frozen card. So every component lies inside one class.
*Proof.* A movable run is in one suit with ranks in order, so it contains no dealt contact and no face-down card. If it holds a frozen card, the lowest card it holds is therefore the anchor. Lifting it turns a card or opens a dealt contact, and both are irreversible (theorem 4). After an undoable move the anchors are the same, since it creates and removes neither face-down cards nor dealt contacts. ∎

The converse fails: a class can hold several components.

**Theorem 6 (stock rows: no).** If a row is left, a component with N positions without an empty column has exactly N different exits by stock row. Whoever needs these exits as positions must produce N of them.
*Proof.* If the row finishes no run, take it off again: the old position is back. In general let two different positions P and Q of the component give the same result. Both start with the same cards and the same face-down cards, and the result has the same cards left, so both lose the same suits. If each suit leaves from the same column in both, put the run (without its ace, which came with the row) back on that column and take off the rest of the row: P = Q. Otherwise some suit u leaves from column k in P and from another column j in Q. Then the row brings an ace of u to k and to j, which are both aces of u. In P no run leaves from j with that ace, so the result has that ace on top of column j. In Q the result has at j what lay under the finished run, so an ace of u was there before the row. That would be a third ace of u. ∎

**Theorem 7 (other exits: few classes).** The exits by a move other than a stock row fall into a bounded number of classes, however large the component: a move that lifts the anchor of column c and finishes no run always leads to the same class, whatever the rest of the arrangement. That is at most 10 classes. A move that finishes a run leads to a class fixed by the suit, by the lifted anchor if any, and by which king of that suit is used.
*Proof.* The frozen cards of the other columns are untouched. Column c loses its anchor, and its new anchor follows from the cards below, which are frozen and the same throughout. The movable cards gain the lifted anchor. A finished run takes 13 known cards; whether its king was movable or the anchor of a certain column fixes what stays frozen. ∎

So the list of *candidate* classes can be read off a single position. Two things still need work inside the component:

1. **Can the exit happen?** The anchor of column c can leave if some position of the component has only cards of the anchor's suit above it, and at the same time an open card of the next rank elsewhere or an empty column. That is a reachability question about the component. No shortcut is proved here.
2. **Which component of the target class is entered?** One entry for each is enough (theorem 4a).

**Measured** (`tools/classes`, arrangements listed completely where a class has at most 20,000; positions on 64 winning lines):

| Rows dealt | Positions listed | Classes with a single component | Most exits of one component | Most exit classes | Most exit components |
|---|---:|---:|---:|---:|---:|
| 3 | 17 of 17 | 7 | 720 | 7 | 26 |
| 4 | 33 of 92 | 10 | 12,816 | 8 | 230 |
| 5 | 24 of 315 | 10 | 6,816 | 9 | 13 |

A second run with a limit of 200,000 arrangements (24 hard lines) met components with up to 47,520 exits after the last row, in at most 9 classes and, where counted (6 of 12), at most 8 components. (Stock rows not counted.) No exit left the predicted classes. The large classes are missing from the table, so it says nothing about them.

What this means for a search after the last row: thousands of exits can be replaced by a dozen entries. The inside of the component still has to be explored, but it can be done with one bit per arrangement and nothing needs to be kept afterwards except the entries. Before the last row theorem 6 stands in the way, unless a rule condemns most rows at once.

**The laptop's index.** By its description (frozen and movable cards, suit orders times layouts) its class looks like the class defined here: movable cards are placed rank by rank, which separates the *shape* (which rank goes where) from the *suits* within each rank. In its example 329 million of 678 million places were reached. Either the class has several components or some places are not legal arrangements. This is a guess until the laptop's definition is known (`laptop_questions.md`).

## Lost, unproved and hard to prove

Three statements that must not be mixed up:

- **Lost**: no legal play wins. A fact about the position.
- **Proved lost**: a certificate or a complete listing is in hand. The support certificate is incomplete: it condemns only lost positions, but not all of them.
- **Open**: neither a win nor a proof is in hand. This says something about the methods and the effort spent, not about the position.

So the share of moves *proved* losing is a lower bound for the share of losing moves, and the open ones may only be added to get an upper bound. Features that go with *proved* mistakes may go with being lost, or with being easy to condemn. The data cannot separate the two. The certificate looks at which cards have never moved, so it sees mistakes about dealt and buried cards better than mistakes of arrangement.

A finished run that must leave at once can also cost the win. Six of the 12 completions proved losing (three of seven deals) can be won if that one run may stay on the table and all other rules are kept. In five of the six the move would then be undoable, so theorem 1 gives the win at once. The other six are lost even so: the rule condemns the position with the run in place, and its relaxed game lets a finished run stay or leave. There the harm is in the cards lifted or turned, not in the removal.

The monotonicity statement needs nothing special about Spider and is folklore for any one-player game; that verdicts are constant on components is standard as well. What is particular to Spider is part (b) of theorem 4. No claim of novelty is made before a literature search.

## Method

1. `tools/mistakes`: every position of a complete win is winnable. Every *other* legal move from it is tested. Theorem 1 settles the undoable ones. The rest are tested with the support certificate, then with a complete listing of at most 30 positions. A move proved losing gives a pair of positions one legal move apart, one with a verified win and one with a proof of loss.
2. `tools/turning`: the stored failed lines of deals that were won later. L comes from stored wins, beams and listings, U from the certificate and complete listings. The untried position in the middle of the widest open stretch is tried next, with growing effort.
3. `tools/check_pairs.py`: every lost position is proved a second time by `certify/winless.c`, which shares no code with the search programs.

Results and tables: [`reports/no-return/README.md`](../reports/no-return/README.md).
