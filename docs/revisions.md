# Revisions

Before publication, the author and committer of the first 25 commits were changed from a local placeholder to the owner's GitHub account. Files, dates and messages are identical; the commit ids are not.
Older reports and the experiment databases quote the original ids. The freeze is enforced by hashes of files and folders, which did not change.

| Original | Published | Date | Subject |
|---|---|---|---|
| `c00d2516f8bb` | `4be2dd642555` | 2026-12-26 | Reference engine, verifier, optimized engine, search portfolio, structural prover |
| `752203745b24` | `f12f34b84aa5` | 2026-12-26 | Experiment runner, statistics, dashboard, reports, documentation |
| `62123250ac34` | `3b99ae8d80c6` | 2026-12-26 | Tighter structural proof, GPU expansion test and batched GPU beam |
| `20b51aeeee48` | `16c624a30e3a` | 2026-12-26 | Tuned weights v1, Python tests, GPU experiment backend, docs |
| `01e77109e8f6` | `5e1d47732caa` | 2026-12-26 | Generalised stuck and capacity proofs, hybrid proof search |
| `030dde645375` | `142ae07bad5b` | 2026-12-26 | Preliminary results, freeze command, status and log |
| `1d447a5f3918` | `a0db375a3e9a` | 2026-12-26 | Pre-freeze audit: overflow telemetry, stricter freeze, adversarial proof tests |
| `bd695a56fbda` | `2674a60e1f0d` | 2026-12-26 | Audit report and declared primary analysis |
| `337a71368601` | `9c7e40eca661` | 2026-12-26 | Freeze primary methodology |
| `b4ca0579a12c` | `30fd2f0dc08d` | 2026-12-27 | Chain proof, two-phase search, shuffle-origin study |
| `960323e9b731` | `3d73a2322c95` | 2026-12-27 | Archive search, chain mutation tests, study report, GPU profiling mode and structural screener |
| `33f97e1607e4` | `302818161d84` | 2026-12-27 | Recorded archive runner |
| `39bd96da8fe2` | `4838fb4b8a0e` | 2026-12-27 | Primary study report, GPU profiling split and batched clears |
| `97aba975b277` | `b82ceb0adb1a` | 2026-12-27 | Loss proofs by enumeration to the first event, independent checker, column timing study |
| `271603d0354f` | `625673354c7e` | 2026-12-27 | Phase report, per-deal dataset, architecture notes |
| `ec8cd19bc9fa` | `03ea4d304e4d` | 2026-12-27 | Final phase results: 999,920 won, 8 proven lost, 72 open; status, log, methodology notes |
| `ad591fb21b68` | `28e05bdf6076` | 2026-12-27 | Loss certificates with standalone C checker, support rule, exact closure, conjecture study on reduced games, dead-stock lemma |
| `a186be3ac128` | `f8b0ec079a2b` | 2026-12-27 | Finishing theorem with constructive program, support rule documentation, structural billion results |
| `d5856bcf8c4f` | `58e295277138` | 2026-12-27 | Replication comparison written before the replication finished; chained GPU search from starting lines |
| `45de8ee99733` | `381cbb47d34b` | 2026-12-27 | Constructed lost deals reaching every milestone; support rule with structural pruning; natural late-event screen |
| `ea410260cac7` | `a3afc96d73b9` | 2026-12-27 | Archive comparison on the 72 open deals; last-row decision tool; faster support rule |
| `aeb06a67304b` | `7ea19f53935b` | 2026-12-27 | Natural deals that can empty a column and are proven lost; second support-rule program; exact search report |
| `003a676f6616` | `e9e48f170fed` | 2026-12-27 | Five natural lost deals with an empty column, filtered archive, artifact texts and figures |
| `c32dbcf0f6b1` | `6d65711e41f4` | 2026-12-27 | Primary study results and phase report (documents only; code stays frozen) |
| `6445be2192d0` | `bfa4dd91e962` | 2026-12-27 | Merge branch 'main' into phase4 |

Check a frozen folder: `git rev-parse freeze-primary-v1:core` must print the value of `code.core` in `configs/frozen_methodology.json`.
