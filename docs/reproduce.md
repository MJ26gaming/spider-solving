# Reproducing the results

Minutes unless noted. Times are from a Ryzen 7 7700 and an RX 9070 XT.

## Check the current checkout

Run commands from the repository root. The first two checks use Python 3 and leave the reports unchanged.

    python3 certify/wincheck.py reports/replication-open/wins.txt
    python3 tools/update_combined.py --check

The first command replays the replication follow-up wins. The second checks the exploratory counts and generated report using stored evidence and loss lists. Neither reruns the original two million searches or regenerates every loss proof. See the [data manifest](../data/README.md).

## Regenerate a natural deal

For one of the [natural counterexamples](../reports/natural/README.md), regenerate the deck and run the independent Python support check. The second command takes more work than a replay.

    deck=$(PYTHONPATH=python python3 -m spiderlab.xostream 5026302736 | cut -d " " -f 2)
    PYTHONPATH=python python3 -m spiderlab.checksupport "$deck" 2

## Loss certificates

    cc -O2 -std=c99 -o losscheck certify/losscheck.c
    ./losscheck certify/losses/459237.cert
    python3 tests/test_certificates.py                           # damaged and false certificates must be rejected

## Build and tests

For a minimal CPU example see the [quick start](../README.md#build-the-cpu-solver). GoogleTest enables additional tests. Use `-DSPIDER_GPU=ON` for the optional HIP solver on supported AMD hardware. The study used an RX 9070 XT (`gfx1201`).

    cmake -B build -G Ninja && cmake --build build && ctest --test-dir build
    tools/build.sh late lastrow support_try small closure miles archive4
    python3 tests/test_python.py

## The studies

Use tag `freeze-primary-v1` for the original program. The published branch continues to change. From a full clone with tags, create a separate working directory and check the [frozen hashes](revisions.md).

    git worktree add --detach ../spider-frozen freeze-primary-v1
    cd ../spider-frozen

The runner checks source, settings and size against the freeze. Use fresh databases and the original hardware requirements for full experiments. The following commands illustrate the replication workflow. Substitute your own database and loss-list paths and output directory.

    PYTHONPATH=python python3 -m spiderlab --db data/replication.db gpu replication-main --states 1000000      # replication run; about 2.7 h
    PYTHONPATH=python python3 -m spiderlab --db data/replication.db verify --dataset replication               # replays every win
    PYTHONPATH=python python3 -m spiderlab.replicate PRIMARY.db research-main losses1.txt REPLICATION.db replication-main losses2.txt OUT.md

## Evidence and publication

Run `tools/recount.sh` in a disposable development checkout to rebuild evidence files. Routine runs leave Markdown unchanged. The principal coordinator reviews the evidence and refreshes generated tables with `SPIDER_PUBLISH_DOCS=1 tools/recount.sh` in an isolated checkout, then updates the narrative and runs `python3 tools/update_combined.py --check`. Keep the frozen studies unchanged. See [documentation ownership](../AGENTS.md).

## The screens

Return to the development checkout for these separate, large experiments.

    tools/structural_billion.sh                                  # structural losses in one billion deals, 23 min
    tools/natural.sh 5000000000 1000000000 4 data/natural/late # first possible event for another billion, under 10 min
    build/lastrow 300000 50000 300000 11 < data/natural/stage5.txt
