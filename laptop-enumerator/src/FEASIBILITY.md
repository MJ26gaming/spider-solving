# How far the indexing method generalizes, and what limits it

Status 2026-12-27, written while the run was in progress. Measurements are from that run; it is not complete.

## 1. What the mathematics needs

INDEXING.md uses only these facts about the rules:

1. A move takes a suited, descending run and puts it on a card one rank higher (any suit) or on an empty column. (Lemmas A and B.)
2. Face-down counts and stock only decrease, removed runs only increase. (Theorem 1.)

So the decomposition and the index apply to **any position of any deal**, not only to positions near a given deal, provided every card including the face-down ones is known. A class is defined by the position itself. The number of columns, decks and suits does not enter the proofs. Variants that change rule 1 need new lemmas: if a move could create a break, the order of classes is lost.

**The code is narrower than the mathematics.** It is four-suit, two-deck, ten-column Spider only: removed runs take 2 bits per suit (at most 3; two-suit and one-suit games need up to 4 and 8), a face-down count takes 3 bits, a rank has at most 8 movable cards, and a space is limited to 2^46.

## 2. What the method does and does not reduce

It reduces **memory per state** (from about 90 bytes to bits) and the size of checkpoints. It does **not** reduce the number of states or moves: time stays proportional to them. No new symmetry is used beyond column order after the last deal.

The index is not tight. Unreachable configurations and non-canonical indices waste bits; measured occupancy of completed classes ranges from about 1% to 64%.

## 3. Why the space grows exponentially

`space = layouts x suit orders`.

**Suit orders** `S = product over ranks r of m_r! / product over suits of m_{r,s}!`, where `m_r` counts the movable cards of rank r. Each extra movable card of a rank multiplies `S` by up to `m_r`, so `log S` grows faster than linearly while ranks fill up. One rank contributes at most `8!/2^4 = 2520`, so `S <= 2520^13`, about 2^147.

Median `log2 S` for random sets of movable cards (computed, 2001 samples each):

| Movable cards | 13 | 27 | 33 | 39 | 45 | 52 | 62 | 104 |
|---|---|---|---|---|---|---|---|---|
| log2 S | 4 | 16 | 23 | 31 | 40 | 51 | 68 | 147 |

**Layouts** are bounded by `min( product over columns of the number of choices, product over ranks of C(10, m_r) )`. A column with an anchor of rank a has `a+1 <= 13` choices; a column with nothing frozen has 92. So free columns add up to 6.5 bits each. In the class that stopped the hash-set run, layouts were 2^13 and suit orders 2^16.

**What makes movable cards increase.** Movable = cards on the table - face-down - frozen. Within a layer the frozen part shrinks as breaks are destroyed, and the run processes each layer from many breaks to few. So classes get larger as a layer proceeds.

## 4. Predicting feasibility

**For one class: yes, exactly and before enumerating it.** Its space follows from the frozen parts alone, by a small counting recursion (microseconds to milliseconds). Memory for the two bit arrays is `space / 4` bytes, less if pages stay untouched. The checkpoint header of every waiting class already stores it.

**Occupancy, and so the number of states and the time: no.** It is only known after closing the class.

**For a whole position or deal: not yet.** Which classes are reachable is only known by exploring. A cheap screen exists but is weak: if even the largest class a layer could hold (no breaks) fits in memory, every class of that layer fits. Positions from real deals with many face-up cards fail this screen.

## 5. Consequence for the current run

The engine refuses a class whose two bit arrays exceed 16 GiB, i.e. a space above about 2^36 (6.9e10). It stops cleanly with the checkpoint intact.

Largest waiting class by breaks, layer 1011 (from checkpoint headers at 18:33):

| Breaks | 29 | 28 | 27 | 26 | 25 | 24 | 23 | 22 |
|---|---|---|---|---|---|---|---|---|
| log2 space | 29.3 | 30.3 | 27.7 | 29.3 | 29.3 | 31.3 | 31.3 | 32.6 |

The trend is roughly half a bit per break destroyed, uneven. **If it continues and such classes are reachable, a class will exceed 2^36 at around 15 breaks** and the run will stop there. This is an extrapolation from eight points, not a prediction of fact.

## 6. Ways past that limit (not built)

| Option | Effect | Note |
|---|---|---|
| Allow a larger share of memory to one class | about 2^36.5 | small gain |
| Keep bit pages compressed in memory, unpack on use | checkpoint pages compressed about 40 times; in-progress pages will compress less | exact; the most promising |
| Split a class's index range into slices kept on disk, iterate until nothing waits | limited by disk and time | exact; moves cross slices |

Time is the other limit: a space of 2^36 at 30% occupancy is 2e10 states, about four hours at 1.4 million per second.

## 7. Memory or time? (added 2026-12-27, about one hour into the run)

| Measure | Value |
|---|---|
| Expansion rate | about 1.5 million positions a second over 16 threads |
| Peak resident memory of the run | 0.6 GiB |
| Free disk | 12.4 GB, steady |
| Occupancy of closed classes | 41% overall, median 26%, 1.4% to 64% |
| Outgoing classes per batch of a large class | about 8 |
| Compression of bit pages (small classes) | 28 to 62 times |
| Waiting arrivals | 5.4 billion, rising |

So far **time** is the limiting cost in practice and memory is not. The first **hard** limit is memory-like: the engine's
refusal of a class above about 2^36 configurations (section 5). Which comes first cannot be said yet: the total number of
positions is unknown, and the growth of class sizes is read from eight uneven points. No completion time is estimated.
