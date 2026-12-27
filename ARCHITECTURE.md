# Architecture

| Part | Files | Notes |
|---|---|---|
| Cards, moves, text formats | `core/include/spider/card.hpp`, `core/src/card.cpp` | |
| Generator, SHA-256, plspider deal family | `deal.hpp`, `deal.cpp` | spec in `docs/rules_and_format.md` |
| Reference engine | `reference.hpp`, `reference.cpp` | simple, slow, copies positions; also brute-force enumeration |
| Verifier | `verifier.hpp`, `verifier.cpp` | separate library, shares no code with the engines |
| Optimized engine | `board.hpp` | templated on columns and ranks; reduced games use the same code |
| Evaluation | `weights.hpp`, `weights.cpp`, `default_weights.inc` | linear; expanded to tables per stock stage |
| Heuristic search | `search.cpp` | beam, portfolio, multistart, greedy, dfs, bestfirst |
| Exact search | `exact.hpp` | full states, byte equality, all moves |
| Structural proof | `structural.cpp` | argument in `docs/proofs.md` |
| CLI | `apps/spider.cpp` | `worker` speaks one line in, one JSON line out |
| GPU | `gpu/expand.hpp`, `gpu/beam.hip.cpp` | HIP; optional |
| Orchestration | `python/spiderlab/` | `runner` (scheduler), `db` (schema), `stats`, `report`, `dashboard`, `tune`, `verify` (third checker) |

## Optimized engine

`Packed` is a 128-byte state: cards of all columns back to back, column lengths, hidden counts, deals made, runs done.
`Board` is the working form. Each column keeps prefix arrays of score, hash and same-suit run length, so the
score of a child needs only the moved cards and a ten-column mobility term. `childScore` and `childHash` evaluate a move without
making it; only selected children are materialised. Everything a card contributes to the score may depend on the cards beneath it
in its column, but not on other columns (apart from mobility and the count of empty columns).

Column hashes are salted with the column number while stock remains and unsalted afterwards, because columns are only
interchangeable once no more cards will be dealt.

## Beam search

One beam per stock stage. Each level expands the frontier and keeps the best W new children. Every expanded state that may legally
deal is also dealt, and the best W *dealt* states over all levels seed the next stage. So states are compared after seeing the
next ten cards, and lines of different length compete. The portfolio repeats with width 32, 128, 512, ... until solved or out of time.

## Trust boundaries

- `SOLVED` requires `verifySolution`; the database has a CHECK constraint for it. `spiderlab verify` replays everything again in Python.
- `PROVEN_UNSOLVABLE` comes only from `structural.cpp` or an exhausted `exact.hpp` search.
- `attempts` rows cannot be updated or deleted (triggers). Classifications are a view.
- Workers are separate processes: no shared state, and a crash costs one job.
