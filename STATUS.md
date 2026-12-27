# Status (2026-12-27)

| Dataset | Kind | Deals | Won | Proven lost | Unknown |
|---|---|---:|---:|---:|---:|
| `research` | **frozen primary study** | 1,000,000 | 999,831 | 3 | 166 |
| `research` | with exploratory work | 1,000,000 | 999,962 | 9 | 29 |
| `replication` | **frozen replication** | 1,000,000 | 999,844 | 3 | 153 |
| `replication` | with exploratory work (`reports/replication-open/`) | 1,000,000 | 999,865 | 6 | 129 |
| `structural-billion` | screen, structural rule only | 1,000,000,000 | not searched | 2,618 | |
| `xo`, 5 to 6 billion | screen, structural rule and a targeted proof search | 1,000,000,000 | not searched | 2,689 | |
| `validation` | development, all runs | 10,000 | 10,000 | 0 | 0 |
| `dev` | development, all runs | 10,000 | 9,998 | 0 | 2 |

## Next

1. The 29 open primary deals: archive search and GPU beams from milestone lines have stopped yielding (`reports/open72/`); a different method is needed.
2. Unpruned enumeration of deal 5740341719 (see `packages/`).
3. Archive search, then GPU beams, on the 129 replication deals still open, stored apart from the frozen run (`reports/replication-open/`).
