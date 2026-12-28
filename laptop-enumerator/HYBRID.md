# Experimental indexed support traversal

From this directory in the full repository, run `sh hybrid-test.sh` with a C++20 compiler, Python 3, zlib and zstd development headers. Keep at least 6 GiB free for the engine's disk reserve. The script compares the full engine's unfiltered successors against the desktop reference on seeded walks and a winning control. It then times three one-thread runs per build on deck.txt up to rank 102495, tests cross-mode and wrong-deck refusal, and compares a resumed ledger with an uninterrupted one. That rank was selected after a short pilot. The timings include disk commits.

For an uncapped-by-rank experimental binary use

```sh
mkdir -p bin
g++ -O2 -std=c++20 -pthread -I../core/include -DINDEXED_SUPPORT=1 src/spiderbm2.cpp -lz -lzstd -o bin/support
deck=$(cat deck.txt)
bin/support init "$deck" work-support
bin/support run "$deck" work-support 1 30
```

Repeat the run command to resume with the same build and deck. The time limit applies between batches. Exit 20 indicates a pause. Keep one writer per directory. Use a new directory after any rule or budget change. The experimental ledger is incompatible with the baseline audit and conversion tools.

Only transitions leaving an indexing class are tested. The integer macro sets the abstract-state budget per transition. Repeated exits can be tested repeatedly. Every inconclusive result stays eligible. Counters for tests, rejections and limits cover the current process only. Counts describe a filtered traversal. Frontier exhaustion gives no independently certified verdict. The reference test checks move generation and does not establish soundness of the support proof.

## Validation at 67a9228

From the repository root run the following on Linux with Python assertions enabled. Allow at least 11 GiB free for the stress test disk guard. The recovery tests deliberately kill only their own disposable test subprocesses.

```sh
sh laptop-enumerator/hybrid-test.sh
sh laptop-enumerator/paired-test.sh
sh hybrid-validation/check.sh
```

The extended checks exercise recovery, compressed pages, thread counts and the support rule on reduced games. The three-column test shares reference move generation between the filtered and unfiltered searches. It does not exercise the full-size bitmap codec. The replay step uses the two public no-return fixtures. The earlier, larger synthetic replay sample described below is separate.

- The reduced test agreed on all 2,160 layouts and exhaustively checked 600 distinct rejected states. The reference and bitmap move generators agreed on 1,890 full-size transitions.
- Five thread counts from 1 through 16 gave the same closed classes and pending page contents on a fixed prefix. Recovery agreed after five crash points. The zero-cache test reproduced the final ledger of a known winning ending. All crashes were injected after initialization.
- On 5,653 synthetic CUDA-found wins, replay checked 1,012,867 pre-move visits at each of budgets 1 and 64. Neither rejected a winning path. Budget 1 always hit its limit. Budget 64 hit it 998,984 times. These correlated visits on selected wins cannot establish proof soundness.
- On one selected prefix of natural deal 5740341719, the median over three single-thread trials fell from 3.237 to 2.705 seconds at budget 1. Eight shallow openings through the rank 383 boundary gave zero rejections at all six budgets from 1 to 1,500. No general speedup has been established.

The hybrid remains experimental. Keep the independent exhaustive build for certification. Results above are from x86-64 Linux. ARM64 tests of the original enumerator do not cover this variant.
