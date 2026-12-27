# Status (2026-12-27)

Primary study finished and verified. Replication not started; its dataset has never been generated.

| Dataset | Deals | Verified won | Proven lost | Unknown | 95% lower bound |
|---|---:|---:|---:|---:|---:|
| **research, frozen study** | 1,000,000 | 999,831 | 3 | 166 | **99.9808%** |
| research, with later exploratory work | 1,000,000 | 999,920 | 8 | 72 | 99.9904% |
| validation, all runs | 10,000 | 10,000 | 0 | 0 | 99.97% |
| dev, all runs | 10,000 | 9,998 | 0 | 2 | 99.94% |
| replication | 0 | | | | untouched |

Simultaneous 95% interval for the share of winnable deals: 99.9804% to 99.99994% (frozen), 99.9900% to 99.99965% (with later work).
The dev and validation rows were used for tuning and repeated attempts; quote the research rows.

Read `reports/phase3/report.md` first, then `reports/research-main/report.md`.

## Branches

- `main`: the frozen program. Do not change `core/`, `gpu/`, `apps/`, `CMakeLists.txt`, `runner.py`, `db.py`, `verify.py`, `stats.py` or rebuild until replication has run.
- `phase3` (worktree `../spider-dev`): all new tools and the faster GPU solver.

## Next, in order

1. Replication, about 2.7 h of GPU time, from the main tree:

       PYTHONPATH=python python3 -m spiderlab gpu replication-main --dataset replication --count 1000000 --widths 200,2000,16384,131072,1000000 --states 1000000 --solver-args "--fanout 40"
       PYTHONPATH=python python3 -m spiderlab gpu replication-main --states 1000000        # resume

2. Proofs of loss for deals that can empty a column but too late.
3. Enumeration on random `explore` deals, for a rate of provable losses.
4. Optional: a billion-deal structural screen, about 2 minutes (estimate).

## Known limits

- 72 research and 2 dev deals are unknown. That is not evidence that they are lost.
- The loss proofs rest on a written argument checked by tests and two programs, not on a formal proof.
- GPU results are not reproducible bit for bit. Wins are verified, so only efficiency varies.
- Archive search results depend on time limits and machine load.
