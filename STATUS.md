# Status (2026-12-27)

| Dataset | Kind | Deals | Won | Proven lost | Unknown |
|---|---|---:|---:|---:|---:|
| `research` | **frozen primary study** | 1,000,000 | 999,831 | 3 | 166 |
| `research` | with exploratory work | 1,000,000 | 999,978 | 11 | 11 |
| `replication` | **frozen replication** | 1,000,000 | 999,844 | 3 | 153 |
| `replication` | with exploratory work (`reports/replication-open/`) | 1,000,000 | 999,972 | 9 | 19 |
| `structural-billion` | screen, structural rule only | 1,000,000,000 | not searched | 2,618 | |
| `xo`, 5 to 6 billion | screen, order rule (3,338) and listings (46) | 1,000,000,000 | not searched | 3,384 | |
| `validation` | development, all runs | 10,000 | 10,000 | 0 | 0 |
| `dev` | development, all runs | 10,000 | 9,998 | 0 | 2 |

## What changed after the freeze?

Of the original 319 unknowns, later work supplied 275 replayed wins and 14 additional proofs of loss. The [combined report](reports/combined.md) is generated from both studies. The two billion-deal screens above use separate streams and methods. Their losses do not enter the two-million-deal total.

| Follow-up | Result or next check |
|---|---|
| [Primary](reports/open72/open_now.txt) and [replication](reports/replication-open/open_now.txt) | Classify the remaining deals. Retain the dataset name with each index. |
| [Early starts](reports/early-starts/validation.md) | On 300 fresh hard deals the tuned method won 277 and random starts won 275. The primary comparison did not establish an improvement. |
| [Failed lines](reports/no-return/README.md) | Four lines from three deals have a single decisive move bracketed by verified evidence. |
| [Natural deal 5740341719](reports/natural/README.md) | The project reports a loss using proof rules. The [independent enumerator](https://github.com/MJ26gaming/spider-solving/tree/laptop-enumerator/laptop-enumerator) pursues a separate unpruned check. |

See the [research summary](docs/summary.md) and the [open questions](docs/open_questions.md). This snapshot records the evidence in this revision. Older reports preserve their original cohorts and results.
