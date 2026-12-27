# Counts of both million-deal samples

Written by `tools/update_combined.py` from replayed winning lines and listed proofs. Do not edit.

| Sample | Kind | Won | Proven lost | Unknown | One-sided 95% lower bound, winnable |
|---|---|---:|---:|---:|---:|
| Primary | **frozen** | 999,831 | 3 | 166 | 99.98080% |
| Replication | **frozen** | 999,844 | 3 | 153 | 99.98218% |
| Primary | exploratory | 999,968 | 11 | 21 | 99.99570% |
| Replication | exploratory | 999,948 | 7 | 45 | 99.99344% |
| Both | exploratory | 1,999,916 | 18 | 66 | 99.99496% |

Frozen: program, settings and analysis were fixed before the first deal; only these rows measure the solver. Exploratory: the same deals, classified further with any method that worked, chosen after the frozen results were known.
A win is a move list that is replayed; a loss is a proof. Which method found it does not matter for the bound, because the deals were fixed beforehand and every unknown deal counts as not won.
For reference: a bound of 99.995% for both samples together takes 1,999,917 wins; there are 1,999,916.
