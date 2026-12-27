# Status (2026-12-27)

| Dataset | Kind | Deals | Won | Proven lost | Unknown |
|---|---|---:|---:|---:|---:|
| `research` | **frozen primary study** | 1,000,000 | 999,831 | 3 | 166 |
| `research` | with exploratory work | 1,000,000 | 999,951 | 8 | 41 |
| `replication` | **frozen replication** | 1,000,000 | 999,844 | 3 | 153 |
| `structural-billion` | screen, structural rule only | 1,000,000,000 | not searched | 2,618 | |
| `xo`, 5 to 6 billion | screen, structural rule and a targeted proof search | 1,000,000,000 | not searched | 2,689 | |
| `validation` | development, all runs | 10,000 | 10,000 | 0 | 0 |
| `dev` | development, all runs | 10,000 | 9,998 | 0 | 2 |

## Next

1. Archive search repeated after the completed-run bug (`reports/completed-run-bug/`), then GPU beams from the new lines, on the 41 open deals of the primary study.
2. Deal 300092: one complete proof that it is lost (`certify/README.md`); counted as unknown until a second program finishes.
3. Unpruned enumeration of deal 5740341719 (see `packages/`).
4. Exploratory work on the 153 undecided replication deals, stored apart from the frozen run.
