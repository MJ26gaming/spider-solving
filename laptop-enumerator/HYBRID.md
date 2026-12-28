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
