# Independent Spider class enumerator

This is the laptop implementation for natural deal 5740341719. The default build enumerates reachable positions without desktop pruning. The [experimental hybrid](HYBRID.md) enables support pruning in a separate build. The snapshot contains source and tests only. A successful test gives no verdict on that deal. The large run was incomplete at packaging.

## DGX Spark smoke test

Run from laptop-enumerator on little-endian Linux AArch64. Use a job with a 64 GiB aggregate cap, including children. The intended compiler is GCC 11.5 with its C++17 library. The build skips CPU-specific tuning. Local tests used Debian x86-64 and GCC 14.2. The project owner also reported a successful ARM64 build and self-test with GCC 11.5 at revision `7de0930`. The reduced-game test covered 142,433 positions and skipped 16 deals above its size cap.

Requirements are a POSIX shell, GNU core utilities, awk, sed, grep, diff, gzip, Python 3, pthreads, and the headers and libraries for zlib and Zstandard (Debian packages zlib1g-dev and libzstd-dev). The optional pyindex.py cross-check also invokes the zstd command. No library sources are bundled. The [licensing policy](../docs/licensing.md) covers this package. Its code uses [GPLv3 only](../LICENSE).

    set -eu
    uname -m
    CXX=g++-11
    export CXX
    "$CXX" --version
    case "$("$CXX" -dumpfullversion)" in 11.5|11.5.*) ;; *) echo "Expected GCC 11.5"; exit 1;; esac
    sha256sum -c SHA256SUMS
    ./build.sh
    ./selftest.sh

If the environment module calls GCC 11.5 g++, set CXX=g++ instead. Stop on failure. Record the commit, bin/built-with.txt and complete output. Expect SELFTEST PASSED. The page store is tested against a reference bit set. A sampled validation must give 234517 states, 625367 moves, 234283 deals and zero empty-column events in the ledger totals used by the test. Five deliberate SIGKILLs exercise recovery in temporary test directories. The test also checks a class against plain hash closure and saved counts, then checks SCCs independently on reduced games. Reduced graphs above the size cap are skipped and counted. Never use the .test binary for research results.

## Checkpoints and resumption

For a new run only, use a new directory outside the checkout. This initializes the full enumerator, which is separate from self-tests.

    bin/spiderbm2 init "$(cat deck.txt)" ../../work-5740341719

Alternatively transfer only a stopped snapshot of the same deal, preserving the original. Compare the deck and file hashes before import. Never merge ledgers or run two writers. Use trusted checkpoints only. The ledger does not authenticate the input deck. With a stopped copy at ../../stopped-copy and a nonexistent destination, run

    ./import.sh ../../stopped-copy ../../work-5740341719

After either initialization or import, use a bounded pilot in a memory-limited job. The default page limits cover only part of total memory. Watch disk and aggregate peak memory. The following example uses four threads for up to 600 seconds between safe pauses.

    rc=0
    ./resume.sh ../../work-5740341719 600 4 || rc=$?
    case "$rc" in 0|20) ;; *) exit "$rc";; esac
    ./audit.sh ../../work-5740341719

Run exit 20 means paused. Audit exit 3 means incomplete, 1 means failure, and 0 means complete under the ledger checks. Other errors require investigation. A nonzero audit stops a shell using set -e. Only resume from a consistent incomplete directory. Use the same resume command, without initializing again. A repeated memory pause needs a resource review. Verify winning lines independently. A completion audit checks bookkeeping and segment checksums, not mathematical correctness of the move generator.

## Technical map

- [Index and proofs](src/INDEXING.md), [limits](src/FEASIBILITY.md), [SCCs](analysis/scc/COMPONENTS.md), [compression](src/COMPRESSION.md) and [reductions](src/REDUCTIONS.md).
- [Answers](docs/answers_to_desktop.md) to [the desktop questions](../docs/laptop_questions.md) and [ledger and interface](docs/desktop_interface.md). These are research notes from the source snapshot. Large datasets, active checkpoints and historical benchmark inputs are omitted.
- src/spiderbm.cpp is the baseline bitmap engine. src/spiderbm2.cpp adds the adaptive page store. Both use the same local codec and rules. bin/classclose --check accepts one class of text entries on stdin. The optional WITH_SUPPORT path is disabled. A single class can hold multiple SCCs.
- [Transfer notes](TRANSFER.md) describe the original package. The snapshot consolidates matching include files in src, adjusts include paths, adds interface and SCC build targets, and checks test exit codes and fixture output. No desktop solver code is linked into the default build.
