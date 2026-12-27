# Audit of the earlier results

## 89 wins or 91?

Both, counted differently. The three follow-up searches won 64, 25 and 2 deals, which adds to 91 wins but 89 different deals.
**Deals 32756 and 452305 were won twice**: by the second million-wide beam and by the first archive search. The two ran at the same time (from 10:56 UTC), so neither knew of the other.

| Search | Wins | Only this search |
|---|---:|---:|
| Archive, 45 s | 64 | 62 |
| Archive, 120 s, other settings | 25 | 25 |
| Second beam of width 1,000,000 | 2 | 0 |
| Won by two searches | | 2 |
| **Different deals** | | **89** |

The totals 999,920 / 8 / 72 were computed from different deals and are right. The table of searches in the earlier report should have said that its rows overlap.

## The loss proofs

Every implication used was gone through again (`docs/proofs.md`, "Four different statements").

- What the eight proofs show: from the deal, **no column can ever be emptied and no run ever completed**. Losing follows, since a win completes eight runs.
- What they do not show: that losing deals in general cannot empty a column. That is false (see conjecture H1).
- The structural rule was derived again by hand and rewritten twice from the text, in C for the certificate checker and earlier in Python. No gap was found.
- One lemma written during this phase was wrong at first (dead stock). It was caught by searching for wins in deals it called lost, and repaired. That is why every new rule here is tested against search as well as argued.

The proofs are mathematical arguments checked by programs. They are not formal proofs in a proof assistant.

## Two kinds of bounds

Earlier wording mixed these.

| | Statement | Kind |
|---|---|---|
| The sample | Of these one million deals at least 999,920 can be won and at least 8 cannot; 72 are undecided | **Certain**, given the certificates. No probability involved |
| The population | The chance that a random deal can be won is at least 99.9904% | **Statistical**, 95% confidence, exact binomial. Needs the shuffle to behave like independent uniform draws |

- Clopper-Pearson was recomputed with scipy and agrees with the project's own code to the printed digits.
- "95% interval" for both sides uses 97.5% on each side. The lower side counts verified wins and the upper side proven losses, so coverage is at least 95% whatever the truth about the undecided deals.
- Bounds from later work on the same deals stay valid, because the sample was fixed first and every outcome is certified. They describe the deals, not the frozen solver.

## Memory accounting

Earlier, only the whole machine was measured. All project programs now start inside one systemd user slice, `spider.slice`. The kernel adds up their memory and refuses to go beyond 24 GiB; `spiderlab.slicemem` logs it every 10 seconds to
`data/phase4-memory.csv`. No system file changes; the setting disappears at logout.
