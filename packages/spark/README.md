# Complete listings on a large-memory machine

Sources only, standard library only, no network, nothing installed outside this folder. x86-64 or ARM64, GCC 11 or later. The compiler is `g++`/`gcc` unless `CXX` and `CC` say otherwise.

    tar xzf spider-spark.tar.gz && cd spider-spark
    ./start.sh 1      # 30 minutes per deal, inside Screen; later ./start.sh 2 (4 hours) and ./start.sh 3 (24 hours)
    ./status.sh       # what is running, how far, what was found; changes nothing
    ./stop.sh         # stops; ./start.sh 1 goes on

`start.sh` runs `run.sh` in a detached Screen session named `spider`, which outlives a logout. Attach with `screen -r spider`, leave with Ctrl-A D.
What a stop or a crash loses: the current deal at the current level, or only its last stage if the last stock row had been reached. Finished deals and finished parts of second proofs are kept. Two runs in one folder are refused.

| Record | Content |
|---|---|
| `logs/progress.log` | start and end of every deal, with time; only ever added to |
| `results/open/summary.txt` | one line per deal and level |
| `results/VERIFICATION.txt` | every deal found lost: VERIFIED only with 64 of 64 parts of the second proof |
| `results/COMPLETE.L1` (L2, L3) | written only when the level is finished: counts, limits, compiler, checksums of the programs, verification |
| `results/SHA256SUMS` | checksums of all result files |

`THREADS` (default: all cores), `MEM_GIB` (default 64) and `DEALS` (default `deals.txt`, most promising first) can be set in front of the command, e.g. `MEM_GIB=96 ./start.sh 2`. The memory limit is a hard limit on the process, so the machine cannot run out because of it.

What happens:

1. It builds both programs, then runs four **controls**: two deals proved lost must come out LOST, two deals with known wins must not. If a control fails, nothing else runs.
2. For every open deal, all legal play is listed. A position is dropped only if a proved rule condemns it. `LOST` is a proof, `WIN` a won position, everything else (time, memory, limits) is `UNKNOWN` and says nothing about the deal.
3. Every deal found lost is proved again by `winless.c`, which shares no code with the first program. A loss counts only when 64 of 64 parts are accepted.

At the end `results.tar.gz` (small) is written. Send it back. It holds all records, the listings' logs and the second proofs.
