# Status (2026-12-27)

This branch preserves an earlier evidence snapshot. See [current counts on main](https://github.com/MJ26gaming/spider-solving/blob/main/reports/combined.md) for subsequent results.

| Dataset | Kind | Deals | Won | Proven lost | Unknown |
|---|---|---:|---:|---:|---:|
| `research` | **frozen primary study** | 1,000,000 | 999,831 | 3 | 166 |
| `research` | with exploratory work | 1,000,000 | 999,974 | 11 | 15 |
| `replication` | **frozen replication** | 1,000,000 | 999,844 | 3 | 153 |
| `replication` | with exploratory work (`reports/replication-open/`) | 1,000,000 | 999,966 | 9 | 25 |
| `structural-billion` | screen, structural rule only | 1,000,000,000 | not searched | 2,618 | |
| `xo`, 5 to 6 billion | screen, order rule (3,338) and listings (46) | 1,000,000,000 | not searched | 3,384 | |
| `validation` | development, all runs | 10,000 | 10,000 | 0 | 0 |
| `dev` | development, all runs | 10,000 | 9,998 | 0 | 2 |

## Planned at this revision

1. Validation of the choice of early starts on fresh deals (`reports/early-starts/protocol_validation.md`), running.
2. The 40 open deals: complete listings through events, third seed of the quality-diversity search. Most methods yield little now.
3. Unpruned enumeration of deal 5740341719 (see `packages/`).

Counts of both samples: `reports/combined.md`, generated. Overview for readers from outside: `docs/summary.md`.
