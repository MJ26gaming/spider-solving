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
