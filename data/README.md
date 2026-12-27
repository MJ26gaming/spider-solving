# Data manifest

Large files are not in Git. This page says what exists, how to make it again and how to check it. Paths are relative to `data/`.

| File | Contents | Size | SHA-256 | Made by |
|---|---|---:|---|---|
| `spider.db` | primary study, development, first exploratory work | 1.40 GB | `f27267f6376d803ec3765919f0ccdcf82a40f2d289757b28c0c2919febe82bb9` | `spiderlab gpu research-main`, see STATUS.md |
| `spider.backup-primary.db` | the same right after the frozen study | 1.40 GB | `986e8a92e5c79215d545e7756a0e167c8cac5f6d9394e243aed8a34e559daad6` | copy |
| `replication.backup-frozen.db` | the frozen replication, copied when it finished | 1.36 GB | `e1881f79891f7e4e61cebc48cb49230f1f53d42bd6b8e8b592b90be7cba9be50` | `spiderlab gpu replication-main` |
| `research-main/first_event.csv` | first empty column on each of 999,831 winning lines | 27.9 MB | `bfc091ffc07faf5465830c78aa9362235b91bb4f52e062d356bebb2566875962` | `python -m spiderlab.events` |
| `natural/stage5.txt` | 22,920 deals whose first event needs all five stock rows | 5.0 MB | `9970a8d2f945febc91fafb432c435dc9e85a0bba3bf81ecc7bae515027326b5a` | `tools/natural.sh 5000000000 1000000000 4 data/natural/late`, then lines with stage 5 |
| `natural/late/*.txt` | the same deals by block of 50 million, in name order | 5.7 MB | `a1de358baa16899f883f1d25c35c3d3643d30a093544fa2084765c72bdc7fb1c` | same |
| `natural/pass1.txt` | support rule from the deal itself, limit 100,000 | 0.7 MB | `7bc441f594c903f1bfb4216605f2def84a2f52d978027461a17e506266c05fed` | `tools/natural2.sh` |
| `certs/5793627660.full.cert` | every position at each stage start, for `losscheck -u` | 10.3 MB | `a6205df49c13fe060c745c47329e1ce06d3b6bb200e163a7e6c48d6fb0e7240b` | `python -m spiderlab.fullcert DECK` |
| `certs/5740341719.cert` | starting positions that the structural rule does not condemn | 13.2 MB | `a82357850dc171e97a84330d7d2202d9550f22171a1e491c145940a583f83778` | `build/enumerate 300000 3 0 DIR` |

**Kinds.** `spider.db`: frozen primary study plus earlier development data and exploratory work, separated by experiment and `kind`. `replication.db`: the frozen replication only.
Deals never need archiving: every deck follows from its stream name and index (`docs/rules_and_format.md`, `python/spiderlab/xostream.py`). What cannot be regenerated exactly are the solutions, because GPU searches are not reproducible bit for bit.

## Database schema

SQLite; definition in `python/spiderlab/db.py`.

| Table | Key columns |
|---|---|
| `experiments` | `name`, `dataset`, `start`, `count`, `budgets`, `solver_args`, `git_commit`, `generator`, `ruleset`, `hardware`, `kind` (`development`, `primary`, `exploratory`) |
| `deals` | `dataset`, `idx`, `deck` (208 characters) |
| `attempts` | `experiment`, `dataset`, `idx`, `stage`, `status` (`SOLVED`, `PROVEN_UNSOLVABLE`, `UNKNOWN`, `ERROR`), `verified`, `solution`, `moves`, timing. Rows cannot be changed or deleted (triggers), and `SOLVED` requires `verified = 1` |
| `sessions` | start, end and outcome of each run |
| `classification` | view: best verdict for each deal |

## Archiving (recommendation, nothing has been uploaded)

A research archive with a DOI, such as Zenodo or OSF, fits better than Git or Git LFS. Suggested contents: a compressed export `index, deck, status, width, moves, solution` for each study, the two databases, and this manifest.
The primary database is 1.4 GB, within the usual limits of such archives. Choose the data licence before uploading.

`losses_explore.txt` (in Git): 80 structural losses among 30 million `explore` deals, used as test data.
