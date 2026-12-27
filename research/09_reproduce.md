# Reproducing the results

Minutes unless noted. Times are from a Ryzen 7 7700 and an RX 9070 XT.

## Without a GPU or any build

    PYTHONPATH=python python3 -m spiderlab.checksupport <deck> 8 # proves a natural lost deal from its deck alone
    PYTHONPATH=python python3 -m spiderlab.xostream 5026302736   # regenerates that deal from its index

## Loss certificates

    cc -O2 -std=c99 -o losscheck certify/losscheck.c
    ./losscheck certify/losses/459237.cert
    python3 tests/test_certificates.py                           # damaged and false certificates must be rejected

## Build and tests

    cmake -B build -G Ninja && cmake --build build && ctest --test-dir build
    tools/build.sh late lastrow support_try small closure miles archive4
    python3 tests/test_python.py

## The studies

The frozen program is branch `main`. Its runner refuses to touch the two study datasets unless source, settings and size match the freeze.

    PYTHONPATH=python python3 -m spiderlab --db data/replication.db gpu replication-main --states 1000000      # resume, or start as in STATUS.md; about 2.7 h
    PYTHONPATH=python python3 -m spiderlab --db data/replication.db verify --dataset replication               # replays every win
    PYTHONPATH=python python3 -m spiderlab.replicate PRIMARY.db research-main losses1.txt REPLICATION.db replication-main losses2.txt OUT.md

## The screens

    tools/structural_billion.sh                                  # structural losses in one billion deals, 23 min
    tools/natural.sh 5000000000 1000000000 4 reports/natural/late # first possible event for another billion, under 10 min
    build/lastrow 300000 50000 300000 11 < reports/natural/stage5.txt
