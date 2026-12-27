# The five conjectures

"Deal" means the starting position under perfect information. A milestone is a property of one reachable position; "a deal can reach it" means some line of play does. H1 to H4 are about deals.
A position on the way being hopeless says nothing by itself: another line may win.

| | Conjecture | Reduced games | Standard 104-card game, constructed deal | Standard game, natural deal |
|---|---|---|---|---|
| H1 | Every unwinnable deal is unable to empty a column | **False** | **False** (deals A, B11, B12, B13) | **False** (deal 5793627660 and four others, see `reports/natural/`) |
| H2 | Two columns empty at once implies winnable | **False** | **False** (A, B11, B12, B13) | open |
| H3 | A completed run implies winnable | **False** | **False** (A, B11, B12) | open |
| H4 | Being able to turn up every card implies winnable | **False** | **False** (B11, B13) | open |
| H5 | Recognizable sufficient conditions for victory exist | true | **True**, proven (finishing theorem) | used on real lines, below |

Constructed deals settle H1 to H4 as universal statements. They say nothing about how often such deals occur at random.

## Reduced games

All 8,109,360 deals of seven small shapes (2 or 3 columns, 3 to 5 ranks) were decided completely; larger shapes were sampled. For each milestone "lost/reached" in `all.txt` counts lost deals among those able to reach it.

- In the shape with 2 columns, 4 ranks and 2 stock rows, 6,532 of the 9,604 deals able to empty a column are lost.
- Two empty columns at once is much stronger: 124 of 3,196 in that shape, 0 in four of the seven shapes.
- These shares must not be carried over to the full game. Few columns make play far tighter. What carries over is only that no general argument of the form "milestone, therefore win" can exist without using the size of the game.
- The two pruning rules were compared with the exact answer on every one of 92.6 million positions: none that can be won was condemned.

## Constructed standard deals

Kept apart in `constructed/`: `deals.txt`, `witnesses.csv` (deck and moves for each milestone), `matrix.md`. They were made by a guided search among deals satisfying the dead-stock lemma, and are **not** part of any random sample.

| Deal | Empty columns at once | Runs completed | All cards face up with the stock used |
|---|---:|---:|---|
| A | 4 | 2 | not found |
| B11 | 2 | 1 | yes |
| B12 | 3 | 1 | not found |
| B13 | 4 | 0 found | yes |

Why they are lost: after the first stock row no move exists at all, whatever was played before (`docs/proofs.md`, "Dead stock"). The milestones are reached before that row. The proof was checked by the Python checker and by 16,000 random games: 80,000 positions after a stock row, none with a move.

## H5: the finishing theorem

If the stock is used up, every card is face up, every column is one descending chain in any mix of suits, and one column is empty, then the position **is won**. The proof is a construction (`docs/proofs.md`), and `Finisher` carries it out from less tidy positions too.

| Winning lines from the primary study, by the beam step that found them | Lines | Construction takes over | Already right after the last stock row |
|---|---:|---:|---:|
| Width 200 | 1,500 | all | 66% |
| 2,000 | 1,500 | all | 59% |
| 20,000 | 1,500 | all | 46% |
| 200,000 | 1,455 | all | 29% |
| 1,000,000 | 235 | all | 21% |

At the take-over about 60 cards are still on the table and about 3.3 runs are done. For hard deals the condition holds later, so it shortens the end of the search but does not by itself settle the hard ones.
It uses ranks (one of each per run), empty columns and the number of chain breaks, which are the ingredients the conjecture named.
