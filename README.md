# Four-suit Spider Solitaire with perfect information

If you knew the location of every card, how often could you win? We found and replayed winning moves for **1,999,950 of 2,000,000 deals**. Proofs rule out a win for 20 more. **30 deals remain open.**

The player knows all 104 cards, including the order of the stock. Face-down cards still have to be uncovered, a stock row requires ten occupied columns, and a completed suited run leaves the table immediately. These [rules](docs/rules_and_format.md) define the question. The results do not estimate a human player's success rate with hidden cards.

[Research summary](docs/summary.md) · [Current evidence](reports/combined.md) · [Reproduction guide](docs/reproduce.md) · [Open questions](docs/open_questions.md)

## What the numbers mean

The two frozen studies measured a solver under a fixed protocol. Later searches revisited the **same deals**. Each row below covers one million deals.

| Study | Replayed wins | Proven losses | Unknown | 95% lower bound on winnability |
|---|---:|---:|---:|---:|
| [Frozen primary](reports/research-main/report.md) | 999,831 | 3 | 166 | 99.98080% |
| [Frozen replication](reports/replication-main/report.md) | 999,844 | 3 | 153 | 99.98218% |
| [Exploratory primary](reports/open72/README.md) | 999,978 | 11 | 11 | 99.99685% |
| [Exploratory replication](reports/replication-open/README.md) | 999,972 | 9 | 19 | 99.99616% |

Across the two original samples the exploratory **one-sided 95% lower confidence bound is 99.99683%**. Every unresolved deal counts against that bound. The observed win fraction is 99.9975%. The true probability of winnability remains unknown.

The [frozen comparison](reports/replication-main/comparison.md) evaluates the original solver. The [combined report](reports/combined.md) tracks what has since been established about the deals. See the [statistical method](docs/methodology.md) and [limitations](docs/limitations.md).

![Deals still unsolved at successive beam widths in the two frozen samples](docs/figures/unsolved_by_width.png)

## Check the evidence

From the repository root, replay the stored wins from the replication follow-up with Python 3. This uses the standard library and needs no GPU.

```sh
python3 certify/wincheck.py reports/replication-open/wins.txt
```

At this revision the checker accepts 128 lines and rejects none. That file covers only the later wins among the 153 originally unresolved replication deals.

A loss requires a different kind of evidence. For primary deal 459237, a standalone C program checks that no legal sequence can empty a column or complete a run. Either event would be necessary on the way to a win.

```sh
mkdir -p build
cc -O2 -std=c99 -o build/check-example certify/losscheck.c
build/check-example certify/losses/459237.cert
```

Expect `ACCEPTED`. A timeout, a memory limit or a search that never finds a winning line leaves the position **unknown**. See the [certificate guide](certify/README.md) and [proof methods](docs/proofs.md).

## What makes a deal hard?

- **Can a deal be lost before the first move?** [Blocking certificates](docs/blocking_theory.md) identify cards that cannot be freed. A [separate billion-deal screen](reports/order-screen/README.md) found 3,338 losses using the order rule alone.
- **Does an empty column guarantee a win?** No. [Natural deal 5793627660](reports/natural/README.md) reaches an empty column, yet an unpruned listing of 509,432,336 positions found no win.
- **When can we guarantee a win?** The [descending theorem](docs/descending_theorem.md) gives a constructive condition after the stock is exhausted. With an empty column and strictly descending ranks in every column, gaps and mixed suits are allowed.
- **Which move loses the game?** [Reversible moves](docs/no_return.md) preserve winnability. The [failed-line study](reports/no-return/README.md) uses a winning continuation on one side of a move and proof of loss on the other.

The mathematical arguments await independent expert review. The project documents [AI assistance](docs/ai_assistance.md), [prior work](docs/literature.md) and [corrections](RESEARCH_LOG.md).

## Build the CPU solver

On Linux use CMake 3.25 or newer, Ninja and a C++23 compiler such as GCC 14. The following builds only the solver and a small test of reversible moves.

```sh
cmake -S . -B build -G Ninja
cmake --build build --parallel 2 --target spider test_undo
ctest --test-dir build --output-on-failure -R '^undo$'
build/spider solve --dataset dev --index 42 --seconds 5
```

For the full test suite, optional HIP build, hardware details and frozen revisions, see [reproduction](docs/reproduce.md), [environment](docs/environment.json) and [revision mapping](docs/revisions.md). The [architecture guide](ARCHITECTURE.md) maps the search engines and checkers. [Work packages](packages/README.md) support experiments on another machine.

## Cite and reuse

Use [CITATION.cff](CITATION.cff) and record the revision, dataset and deal index. Software uses [GPLv3 only](LICENSE), original writing and figures use [CC BY 4.0](LICENSE-DOCS), and original research data use [CC0](LICENSE-DATA). See [scope and attribution](docs/licensing.md) and [third-party notices](docs/third_party.md).

<!-- tools/update_counts.py primary check: 999,978 won, 11 proven unwinnable, 11 unknown; 95% lower bound 99.9968% -->
