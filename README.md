# How many Spider Solitaire deals can be won?

This experimental branch combines the desktop support rule with the laptop bitmap engine. See [hybrid builds, validation and limitations](laptop-enumerator/HYBRID.md).

This branch contains the [independent laptop enumerator](laptop-enumerator/README.md). Its research tables describe the evidence at this branch’s revision. See [the main study](https://github.com/MJ26gaming/spider-solving/blob/main/reports/combined.md) for later results.

A computational study of four-suit Spider with **every card known in advance**: what share of random deals can be won at all, and what makes the others impossible.
Every win is a move list checked by separate programs. Every claimed impossibility has a proof that other programs can check.

> **Status:** research in progress. The primary study and its replication are finished. Not peer reviewed. Written largely with an AI assistant, see [AI assistance](docs/ai_assistance.md). See [licensing](#licence).

## Results

**Frozen experiment.** Program, settings, deals and analysis were fixed before the first deal was generated.

| | Primary study | Replication | Pooled |
|---|---:|---:|---:|
| Deals | 1,000,000 | 1,000,000 | 2,000,000 |
| Won, every line checked twice | 999,831 | 999,844 | 1,999,675 |
| Proven unwinnable | 3 | 3 | 6 |
| Unknown | 166 | 153 | 319 |
| 95% lower bound for the share of winnable deals | **99.9808%** | **99.9822%** | 99.9822% |
| 95% interval (lower side from wins, upper side from proven losses) | 99.9804% to 99.99994% | 99.9818% to 99.99994% | 99.9819% to 99.99989% |

The two agree: none of seven comparisons fixed before the replication finished shows a difference beyond chance. [Comparison](reports/replication-main/comparison.md).

![Share still unsolved at each beam width, both samples](docs/figures/unsolved_by_width.png)

**Exploratory work on the million deals of the primary study.** 999,974 won, 11 proven unwinnable, 15 unknown; 95% lower bound 99.9963%. This classifies a sample that was already fixed, so the bound is valid. It says nothing about the strength of the frozen solver.

**Unknown means unknown.** Failed searches are not counted as evidence that a deal is lost.

| Finding | Kind of evidence |
|---|---|
| 2,618 of one billion separate random deals can never empty a column or complete a run (2.52 to 2.72 per million, 95%). These are only the losses one simple rule can see | Written proof of the rule, every case confirmed by two more programs |
| Some random deals can empty a column and still cannot be won. Deal 5793627660 is one: complete listing of its play, over 400 million positions, no win | Exhaustive computation without pruning, repeated by a separate program. Four more rest on a written pruning rule, checked by two programs |
| Being able to have two empty columns, to complete a run or to turn up all cards does not guarantee a win | [Constructed deals](reports/conjectures/README.md), not random ones |
| If the stock is used up, all cards are face up, every column descends one rank at a time and one column is empty, the game is won | [Mathematical proof](docs/h5_finishing_theorem.md) with a program that plays it out |

![Deals by stock rows needed before the first possible event](docs/figures/first_possible_event.png)

These numbers describe perfect information. A person who cannot see the hidden cards wins far less often. Earlier work and what is new here: [literature](docs/literature.md).

## Check a result yourself

    python3 certify/wincheck.py wins.tsv                       # any winning lines, "deck<TAB>moves"; standard library only
    cc -O2 -std=c99 -o losscheck certify/losscheck.c
    ./losscheck certify/losses/459237.cert                     # an unwinnable deal of the primary study

## Build

Linux, CMake 3.25, Ninja, GCC 14 or Clang 18 or newer, Python 3.12. GoogleTest is needed only for tests. **No GPU is required.**

    cmake -S . -B build -G Ninja
    cmake --build build
    ctest --test-dir build
    build/spider solve --dataset dev --index 42 --seconds 60

Optional: `-DSPIDER_NATIVE=ON` for this machine, `-DSPIDER_ARCH=x86-64-v3 -DSPIDER_STATIC=ON` for programs to copy elsewhere, `-DSPIDER_GPU=ON` for the HIP solver (tested only on an RX 9070 XT, `gfx1201`).
To run searches and proofs on a second computer: [work packages](packages/README.md).

## How it works

| Part | Idea |
|---|---|
| Heuristic search | Beam search in five stages, one per stock row, with widths from 200 to 1,000,000. CPU and GPU versions |
| Archive search | For the hardest deals: collect many different positions, then start small beams from them |
| Impossibility proofs | Rules that bound every card that could ever move, combined with complete listing of play |
| Verifiers | A reference engine, a separate C++ verifier, a Python checker, and two standalone files in `certify/` |
| Experiments | Resumable runner; results in SQLite rows that cannot be changed; freeze enforced by hash |

Code map: [ARCHITECTURE.md](ARCHITECTURE.md).

## Documents

| Question | Where |
|---|---|
| Exact rules, deal generator, file formats | [docs/rules_and_format.md](docs/rules_and_format.md) |
| Statistics, freeze and analysis plan | [docs/methodology.md](docs/methodology.md) |
| All proof methods | [docs/proofs.md](docs/proofs.md), [docs/h5_finishing_theorem.md](docs/h5_finishing_theorem.md), [docs/exact_search.md](docs/exact_search.md) |
| Primary study | [reports/research-main/report.md](reports/research-main/report.md), [later work](reports/phase3/report.md) |
| Replication | [reports/replication-main/report.md](reports/replication-main/report.md) |
| Billion-deal screen | [reports/structural-billion/](reports/structural-billion/) |
| Counterexamples | [natural](reports/natural/README.md), [constructed and small games](reports/conjectures/README.md) |
| Benchmarks | [CPU](reports/bench-1000/report.md), [GPU](reports/gpu-profile/report.md) |
| How to reproduce, data manifest | [docs/reproduce.md](docs/reproduce.md), [data/README.md](data/README.md) |
| Limits and open questions | [docs/limitations.md](docs/limitations.md), [docs/open_questions.md](docs/open_questions.md) |
| Hardware and software | [docs/environment.json](docs/environment.json) |
| Audits of the earlier results | [before the freeze](docs/audit.md), [after the study](reports/phase4/audit.md) |
| Decisions, failures and corrections | [RESEARCH_LOG.md](RESEARCH_LOG.md) |

## Frozen revisions

Tag `freeze-primary-v1` is the exact program of the primary study and the replication; `primary-study-results` adds the first report. Commit ids quoted in older reports are from the private working copy: [docs/revisions.md](docs/revisions.md).

## Licence

Software, including the [laptop enumerator](laptop-enumerator/README.md), uses [GPLv3 only](LICENSE). Original writing and figures use [CC BY 4.0](LICENSE-DOCS). Original data use [CC0](LICENSE-DATA). See [licensing and attribution](docs/licensing.md) and [CITATION.cff](CITATION.cff).
