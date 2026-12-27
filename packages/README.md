# Work packages for another computer

CPU only, no network, no scheduler. Made for an 8-core laptop with 32 GB (Ryzen 9 8945HS), usable on any x86-64 Linux machine with AVX2.

    tools/make_package.sh            # writes data/packages/spider-work.tar.gz: static programs, Python checkers, work lists
    tar xf spider-work.tar.gz && cd spider-work
    ./run.sh selftest                # under a minute; do this first
    ./run.sh unpruned                # proof work: 5740341719 with no pruning rule
    ./run.sh search                  # searches for wins on the open deals of the primary study
    ./run.sh proofs                  # second-program proofs of the five natural lost deals
    ./run.sh collect                 # packs results/ into one file to copy back

Every job can be stopped with Ctrl-C and started again; finished units are skipped. `PROCS` and `MEM_GB` limit use (defaults 6 and 20).

| Package | Population | Result means |
|---|---|---|
| `unpruned` | natural, stream `xo` | every part ACCEPTED: the deal is lost, with no pruning rule involved. A part that is KILLED proves nothing |
| `search` | open deals of the primary study, **exploratory** | each WON line is checked by `wincheck.py`. No win proves nothing |
| `proofs` | natural, stream `xo` | independent repetition of proofs already made |

Results come back as files and are entered under their own experiment names. They never change the frozen results.
