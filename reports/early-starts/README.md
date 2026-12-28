# Early starts: where a search begins

**Exploratory**, except for the validation, whose protocol was fixed beforehand. None of this touches the frozen studies. Deals, starts and settings are stored; tables are written by programs.

*Early start*: list the play up to a stock row (all legal moves, at most 200,000 positions per stage), pick positions, run one ordinary beam from each.

## 1. Where along a winning line does it get easy? (`prefix_tables.md`)

Beams from positions after the first k moves of 162 known winning lines of deals that the frozen studies had left open.

| | width 1,000 | width 8,000 | width 64,000 |
|---|---:|---:|---:|
| won after 1-10 moves | 2% | 10% | 25% |
| won after 21-30 moves | 14% | 41% | 67% |
| won after 51-60 moves | 46% | 72% | 92% |
| earliest successful restart, median | move 48 | move 22 | move 15 |

These are positions *on a winning line*, so the table says how hard the rest is, not how likely a random position wins. Width 64,000 was tried only at every fifth move, the others at every move up to 60.

## 2. Which positions? (`mixture.md`, `diversity.md`)

115 hard deals (73 fresh, 42 that had resisted the frozen study), up to 200 starts after row 3, width 8,000.

| Starts | starts that win | deals won |
|---|---:|---:|
| best-rated | 17.6% | 76 |
| random | 13.4% | **86** |
| worst-rated | 11.0% | 62 |

**No mixture beats random starts alone.** Expected coverage falls from 86.0 deals (b = 0) to 80 (b = 100) and 76-79 (b = 200). On the 42 resistant deals the best ratio looks slightly positive (b = 12 to 17), but judged on deals left out of the choice the gain is negative. An earlier remark of ours that a mixture is plausible is not supported.

**Why fewer deals although more starts win?** Both reasons apply, crowding clearly more:

- *Crowding.* The best-rated positions lie close together: 79% of the cards in the same place for two starts (random: 72%), 97% for the nearest neighbour (89%), and on average 9 different first five moves instead of 32. The k best of the *random* pool, which are spread out, win about ten deals more than the k best of all positions, for every k from 10 to 100 (at k = 40: 68 against 59, 95% interval of the difference 2 to 17).
- *Similar starts share their fate*, moderately: random starts with 80-90% of the cards in the same place win together 1.15 times as often as independent ones would, above 90% 1.28 times.
- *But they do not search the same positions.* At width 1,000 two beams from best-rated starts have 0.2% of their kept positions in common, random ones less than 0.05%; at width 8,000 (10 deals, 6 starts each) 0.4% and 0.02%. The similarity is one of structure, not repeated work.
- *Evaluation errors.* Within a deal the evaluation orders starts only weakly: a winning start is rated above a losing one with probability 0.55 on average. It helps significantly in 15 of 86 deals and misleads significantly in one. Win rates fall only from 15% in the best tenth to 12% in the worst. Of the 14 deals that only random starts won, eight had a single winning random start, so they say little. In 48977 (41 random wins) and 293166 (10) the best-rated failed for a reason other than chance.

**Choosing with distance.** Greedy choice by q + λd (q: share of positions rated lower, d: distance from the nearest chosen start), tried on the stored outcomes with 40 starts: λ = 0 wins 59 deals, every λ from 0.25 up 67 to 71, random starts 66.7 expected. So distance repairs the crowding. Whether it beats random starts is open: that is the validation.

## 3. Validation on fresh deals

Protocol: `protocol_validation.md`; program written before the runs: `tools/validate_starts.py`. Full result: `validation.md`. 200,000 fresh deals, the first 300 that beams up to width 16,000 missed, 200 starts per deal and arm, every win replayed.

| Starts | deals won of 300 | starts that win |
|---|---:|---:|
| evaluation + distance (chosen on the exploratory deals) | 277 | 19.8% |
| distance only | 276 | 16.8% |
| random among the best-rated tenth | 276 | 19.6% |
| random | 275 | 16.9% |
| best-rated | 258 | **22.0%** |
| neighbours of one random start | 238 | 17.1% |

- **Primary comparison: no difference found.** Evaluation + distance against random: 8 against 6 deals, p = 0.79, difference +2 (95%: -5 to +9). The exploratory optimum is not confirmed as better than chance.
- **Confirmed (Holm-corrected):** the best-rated starts cover fewer deals than random ones (5 against 22, p = 0.003), though each wins more often. Spreading the starts within the best tenth removes the loss (19 against 1, p = 0.0001). Neighbours of one start lose far more, with no evaluation involved (1 against 38, p < 0.0001).
- **Mixtures:** no gain, as predicted: +0.4 deals (-0.9 to +2.7) with 12 best-rated starts.

So position quality and coverage are different things, and crowding is what costs coverage. Any choice that spreads the starts does about equally well; the simplest is random.
This holds for these hard deals, row 3, 200 starts and width 8,000.

### Used on the open deals

Random starts at width 64,000 (`tools/earlysplit`), exploratory: 23,764 starts after rows 1 to 3 won 405875, 288734 and 942307, one winning start each; 70,900 after rows 2 to 4 won 34630, 360116, 90487, 485151, 572506 and 784857, 14 winning starts together. All replayed. About one start in 5,000 wins on these deals.

## 4. Equal cost against other methods (one thread, 60 s per deal, width 4,000 chosen on other deals)

| | 73 fresh | 42 resistant |
|---|---:|---:|
| beam with growing width | 39 | 0 |
| archive search | 68 | 3 |
| quality-diversity | 67 | 13 |
| early starts | 59 | 13 |
| at least one | 71 | 21 |

The 42 resistant deals were by definition not won by beams of the frozen study, and the archive search had been tried on them. That row favours new methods.

## 5. Equal budgets on the GPU (`budget.md`)

About 500 GPU seconds for 115 deals each.

- **One beam of width 1,000,000 wins 64 of the 73 fresh deals, 200 early starts of width 8,000 win 66.** On ordinary hard deals the two are equal.
- On the 42 resistant deals it is 0 against 20 or 21. The zero is there by selection: these are deals that such a beam missed in the frozen study.
- Rows 2 and 3 are the best places to start; rows 4 and 5 come too late, row 1 offers too few positions.
- Width 8,000 is a good compromise at this cost: 500 and 2,000 win fewer deals, 32,000 the same number of fresh and fewer resistant ones.
- Coverage still grows between 100 and 200 starts. All rows together win 101 of the 115.

## Data for later learning experiments

`tools/startinfo` writes one row per start: features, evaluation, full board, hash. With the gpubeam output (won or not, GPU seconds, width) that is about 596,000 labelled starts so far. The files are kept locally, not in Git (about 200 MB); they can be made again from the seeds: `tools/earlysplit ROW 200 200000 1 400 PICK`, `gpubeam --width W`. Labels depend on the beam: "lost" means *this beam did not win*, not that the position is lost.
