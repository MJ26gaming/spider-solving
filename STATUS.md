# Status (2026-12-26)

Phases 0-5 implemented; phase 6 (GPU) working and faster than the CPU; phase 8 basic dashboard and reports working; phase 7 not started.

| Dataset | Deals | Verified won | Proven lost | Unknown | 95% lower bound |
|---|---:|---:|---:|---:|---:|
| dev (all runs combined) | 10,000 | 9,997 | 0 | 3 | 99.92% |
| validation (one run) | 10,000 | 9,999 | 0 | 1 | 99.95% |
| research, replication | 0 | | | | locked, never generated |

Unwinnable deals exist: 80 proven in 30 million random deals.

## Next

1. Freeze and run the primary study (about 2.7 h GPU, about 1.5 GB; estimates scaled from validation):

       ninja -C build && export PYTHONPATH=python
       python3 -m spiderlab freeze --widths 200,2000,16384,131072,1000000
       python3 -m spiderlab gpu research-main --dataset research --count 1000000 --widths 200,2000,16384,131072,1000000 --states 1000000
       python3 -m spiderlab gpu research-main --states 1000000        # resume
       python3 -m spiderlab gpu replication-main --dataset replication --count 1000000 --widths 200,2000,16384,131072,1000000 --states 1000000

   A stage runs over all deals before the next, so the interim rate is low until stage 2 finishes.
2. Close the "probably lost" deals. Expect 100-300 per million. Needs a stronger certificate or disk-backed exhaustive search.
3. Learned evaluation (phase 7): trajectories come from replaying stored solutions; score by solve rate at fixed nodes.
4. KPatience port: `core/` has no dependencies. KPatience allows dealing onto empty columns, which this ruleset forbids; solutions found here stay valid there.

## Known limits

- The CPU `portfolio` caps memory through a rough bytes-per-width estimate; the largest measured was 1.4 GB against a 2 GB limit.
- GPU beam results are not bit-reproducible (ties). Wins are verified, so only efficiency varies.
- GPU batches are atomic: an interrupted batch is redone. Pause takes effect between batches.
- The structural proof is a written argument plus two implementations and brute-force tests on reduced games, not a formal proof.
