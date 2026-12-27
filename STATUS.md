# Status (2026-12-27)

| Dataset | Kind | Deals | Won | Proven lost | Unknown |
|---|---|---:|---:|---:|---:|
| `research` | **frozen primary study** | 1,000,000 | 999,831 | 3 | 166 |
| `research` | with exploratory work | 1,000,000 | 999,924 | 8 | 68 |
| `replication` | **frozen, running** | 1,000,000 | | | |
| `structural-billion` | screen, structural rule only | 1,000,000,000 | not searched | 2,618 | |
| `xo`, 5 to 6 billion | screen, structural rule and a targeted proof search | 1,000,000,000 | not searched | 2,689 | |
| `validation` | development, all runs | 10,000 | 10,000 | 0 | 0 |
| `dev` | development, all runs | 10,000 | 9,998 | 0 | 2 |

## Running or next

1. Replication, then its verification and the comparison fixed in advance (`python/spiderlab/replicate.py`).
2. Archive search on the 68 open deals, then GPU beams from archive positions.
3. Unpruned enumeration of deal 5740341719 (needs more memory per process; see `packages/`).

To resume the replication in the frozen tree:

    PYTHONPATH=python python3 -m spiderlab --db data/replication.db gpu replication-main --states 1000000
