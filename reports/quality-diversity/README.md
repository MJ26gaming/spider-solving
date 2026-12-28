# Quality-diversity search

`tools/qd.cpp`. Exploratory. A MAP-Elites archive with several kinds of emitters, meant to keep structurally different positions alive that a beam would discard.

## How it differs from the older searches

| | Beam | Archive search | Quality-diversity search |
|---|---|---|---|
| Keeps | the best W positions of a level | up to K positions per rank pattern, in cells by stage, face-down cards, empty columns, runs | the 3 best positions of every cell of a finer description |
| Expands | one level at a time | one move at a time from random cells; beams of width 500 from cells past a first event | whole narrow beams (64 to 256) from seldom used cells; every survivor goes back to the archive |
| Objective | one fixed evaluation | the same | 24 variants with randomly scaled weights, chosen by how many new cells they open |
| Diversity | none | by cell | also inside each level: half the places go to the best of every niche |
| Repeats | possible | hashed | every second emitter refuses positions that were kept before |
| Dead ends | not noticed | structural rule | starting positions tested with the support certificate and the order rule |

The description uses: empty columns, face-down cards, completed runs, fragmentation of the columns, buried kings, accessible ranks, suits on top, spread of column heights, available moves, most empty columns reached earlier on the line.

## Design set

40 fresh deals (stream `qd-dev`) that beams of width 16,000 had missed. One run each, 20 s on one thread, leaving out one part at a time:

| Variant | Won of 40 |
|---|---:|
| all five parts | 28 |
| without rich description | 32 |
| without random objectives | 31 |
| without proof pruning | 30 |
| without niches | 28 |
| without novelty | 25 |
| none of them | 24 |

One seed and 40 deals: differences of three or four deals mean little. On this set the variant without the rich description was chosen for the test; the full variant was run as well.

## Test

Protocol fixed before the run: 73 other fresh deals of the same screen, never used before, and the 42 primary deals that had been open after the frozen study and were won since. One thread, 60 s per deal, one seed, all jobs in one random order with 14 at a time.
The archive program crashed on three deals (`reports/completed-run-bug/README.md`); it was repaired and run again on all 115, eight at a time, which if anything favours it.

| Method | Fresh deals (73) | Primary deals (42) |
|---|---:|---:|
| Beam, width doubling from 32 | 39 | 0 |
| Archive search | 68 | 3 |
| Quality-diversity, chosen variant | 68 | 5 |
| Quality-diversity, all parts | 67 | **13** |

- Both variants beat the beam clearly: no deal was won by the beam alone (34 against 0 and 41 against 0).
- On fresh hard deals they equal the archive search.
- On the hardest deals the full variant won 12 that the archive search missed and lost 2 the other way (exact p = 0.013, not corrected for having tested two variants).
- **Caution.** The 42 deals are those that earlier archive passes and beams had failed to win, so the archive search starts at a disadvantage there. And the variant that did best was not the one chosen on the design set.

## Coverage: what each method adds

Deals won within 60 s, from `test.csv`. "Alone" means won by this method and by none of the other three.

| | Fresh (73): won | alone | Primary (42): won | alone |
|---|---:|---:|---:|---:|
| Beam | 39 | 0 | 0 | 0 |
| Archive search | 68 | 1 | 3 | 2 |
| Quality-diversity, chosen | 68 | 1 | 5 | 1 |
| Quality-diversity, all parts | 67 | 1 | 13 | 8 |
| **All four together** | **71** | | **16** | |

| Pair | Fresh: either / both | Primary: either / both |
|---|---:|---:|
| Beam, archive | 68 / 39 | 3 / 0 |
| Beam, quality-diversity (all parts) | 67 / 39 | 13 / 0 |
| Archive, quality-diversity (all parts) | 70 / 65 | 15 / 1 |
| Archive, quality-diversity (chosen) | 70 / 66 | 8 / 0 |
| Both quality-diversity variants | 70 / 65 | 14 / 4 |

Added to a portfolio of beam and archive search (68 and 3 deals):

| Added | Fresh | Primary |
|---|---:|---:|
| Quality-diversity, all parts | +2 | +12 |
| Quality-diversity, chosen variant | +2 | +5 |
| both | +3 | +13 |

- The beam adds nothing at this budget: every deal it won, all others won too.
- **On the 42 hardest deals the methods hardly overlap**, even the two variants that differ in one switch (4 deals in common of 14). With one seed each, much of that is chance: which hard deals fall depends on the random start. A second seed of the same method would also add deals. The table therefore does not show how much of the gain comes from the difference in method.
- A union of methods uses the budget of all of them. It is not a comparison at equal cost.

## Deals that were open

All parts, 300 s on one thread per deal:

| Seed | Deals | Won |
|---|---:|---|
| 1 | 82 | 10: 232401, 699389 (primary); 153107, 322718, 328722, 354244, 403924, 435215, 750054, 860919 (replication) |
| 2 | the 72 left | 8: 180075, 302608, 405612, 794345 (primary); 60148, 793619, 928505, 954723 (replication) |
| 3 | the 51 left | **0** |

Why these deals had been missed, and a much cheaper method that follows from it: `reports/early-starts/`.

`test.csv` has the time to the win for every deal and method. Every win was replayed by the verifier.
