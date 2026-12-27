# Spider Research

Measures how many random four-suit Spider Solitaire deals can be won with perfect information, using verified solutions for
the lower bound and checkable proofs for the upper bound.

Start with `STATUS.md` (where things stand), `ARCHITECTURE.md` (code map) and `RESEARCH_LOG.md` (decisions and measurements).
`docs/` holds rules and formats, proof arguments, methodology and literature.

## Build and test

    cmake -S . -B build -G Ninja -DSPIDER_NATIVE=ON -DSPIDER_GPU=ON   # both options may be left off
    ninja -C build
    ctest --test-dir build -j8
    cmake -S . -B build-asan -G Ninja -DSPIDER_SANITIZE=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo && ninja -C build-asan && build-asan/spider_tests
    build-gpu/expand_test                                             # GPU against CPU engine

Needs a C++23 compiler, CMake, Ninja and, for tests, GoogleTest. The Python side uses the standard library; tuning needs
NumPy and plots need Matplotlib (`uv venv .venv --system-site-packages && uv pip install --python .venv/bin/python matplotlib`).

## Use

    export PYTHONPATH=python
    build/spider solve --dataset dev --index 42 --seconds 60
    build/spider show --dataset dev --index 42
    python3 -m spiderlab start NAME --dataset dev --count 1000 --budgets 0.1,1,10,60 --workers 8
    python3 -m spiderlab pause NAME ; python3 -m spiderlab resume NAME
    python3 -m spiderlab gpu NAME --dataset dev --count 10000 --widths 1000,8000
    python3 -m spiderlab retry NAME --dataset dev --budgets 600
    python3 -m spiderlab unresolved --dataset dev --show 1
    python3 -m spiderlab verify
    python3 -m spiderlab report NAME --out reports/NAME
    python3 -m spiderlab dashboard        # http://127.0.0.1:8765

Ctrl-C or SIGTERM stops a run cleanly; `resume` continues it. After a crash, `resume` also works.
