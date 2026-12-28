# Spider class engine: transfer package (deal 5740341719)

Historical packaging note, before the [ARM64 test](README.md). At the time of packaging, the enumeration is running on the laptop and is **incomplete**. This package contains no checkpoint.
The paged engine here has passed only small tests, on x86. It has **never run on ARM64 and was never built with GCC 11.5
or 13**: run `selftest.sh` there first and stop if anything fails.

    ./build.sh                               # CXX=g++-11 ./build.sh to choose a compiler
    ./selftest.sh
    ./import.sh ../stopped-copy ../spider-ckpt
    ./resume.sh ../spider-ckpt 86400 20
    ./audit.sh ../spider-ckpt

**Checkpoint.** Copy `own/work.bm` from the laptop only when its run has stopped, and keep the laptop's copy. The two
machines cannot share or merge work: exactly one of them continues a given checkpoint.

**Memory**. Keep default page budgets and enforce a 64 GiB aggregate limit externally. See README.md.

**Large classes.** Unlike `spiderbm`, this engine does not refuse a class for its size in advance, only if its page tables
alone exceed `SPBM_SOURCE_GIB`. If the bit pages grow past `SPBM_MAX_GIB` it stops (exit 20) without committing the class;
resuming with the same limit will stop at the same place.
