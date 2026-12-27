# The two three-empty positions

**Exploratory.** Question: can the exact positions at the end of the stored three-empty (E3) lines be won?

| Deal | Position | Cards | Face down | Runs done | Result for this exact position |
|---|---|---:|---:|---:|---|
| 275127 | after 148 moves | 78 | 11 | 2 | **winnable** |
| 135347 | after 123 moves | 91 | 26 | 1 | **winnable** |

A line from the first card through the exact position to the win is in `lines.txt`; the positions are drawn in `positions.txt`. Every line was replayed by two programs. So both deals are won, and neither position was a dead end.

GPU beams were started from every position of both lines after the last stock row (`starts.txt`, 204 positions). All 92 of 275127 won. Of the 112 of 135347, 111 won and one (after 69 moves) did not at that width; the positions after it won, so it is winnable too.

**Position and deal are different questions.** A win from a reachable position wins the deal. A proof that a position is lost would say nothing about the deal, because other lines avoid it. No such proof was needed here.

Why the earlier searches missed them: for 275127 the main reason is the bug in `reports/completed-run-bug/`. Its position has two runs done, and a processor beam started there could not report a win. After the repair the first beam of width 3,000 wins.
For 135347 processor beams of width 3,000 fail from the exact position; the GPU at width 100,000 succeeds.
