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
| Capacity and chain proofs | `capacity.hpp`, `chain.hpp` | refinements of the structural rule; chain also bounds when a column can first open |
| Loss by enumeration | `tools/enumerate.cpp`, `python/spiderlab/checkloss.py` | exact play up to the first emptied column; the Python file is an independent checker |
| Archive search | `tools/archive.cpp`, `python/spiderlab/archive.py` | for deals that defeat the beam: diverse exploration, then beams from positions with an open column |
| Other tools | `tools/` | `explain` (what blocks a deal), `firstempty`, `twophase`, `layers` (older enumerator), `scan2` (screens deal streams) |
| Audit | `audit/` | rules against brute force, rule mutants, shuffle statistics, deck features |
| CLI | `apps/spider.cpp` | `worker` speaks one line in, one JSON line out |
| GPU | `gpu/expand.hpp`, `gpu/beam.hip.cpp`, `gpu/screen.hip.cpp` | HIP; optional. `--profile 1` or `2` times the phases |
| Orchestration | `python/spiderlab/` | `runner` (scheduler), `db` (schema), `stats`, `report`, `dashboard`, `tune`, `verify` (third checker), `monitor` (hardware log), `study`, `events`, `mechanism` (analysis of the primary study) |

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
- `PROVEN_UNSOLVABLE` in the database comes only from `structural.cpp` or an exhausted `exact.hpp` search. Losses by enumeration are listed in `reports/phase3/` and count only when `checkloss.py` agrees.
- Held-out datasets need a frozen methodology (`spiderlab freeze`); source, binaries and settings are compared at every start and resume. Later work is stored as `exploratory`.
- `attempts` rows cannot be updated or deleted (triggers). Classifications are a view.
- Workers are separate processes: no shared state, and a crash costs one job.
