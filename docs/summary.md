# Four-suit Spider with perfect information: research summary

For a reader in mathematics or theoretical computer science. State of 2026-12-27.

**Not peer reviewed.** Programs, texts and proofs were written by an AI assistant under the direction of the project's owner; a reviewer's comments led to several results and corrections (`ai_assistance.md`). No proof has been checked by a mathematician or a proof assistant. We claim no novelty; related work is in `literature.md` and `blocking_theory.md`, section 9.

## 1. Question

Two decks of 104 cards, ten columns, five stock rows; all cards are known to the player from the start. Ruleset `spider4-strict-v1` (`rules_and_format.md`): no stock row may be dealt while a column is empty, and completed runs are removed at once. **What share of random deals can be won?**

## 2. What is established

| | Statement | Kind of evidence |
|---|---|---|
| Upper side | At most about 0.019% of random deals cannot be won (primary study, frozen: 999,831 of 1,000,000 won; one-sided 95% lower bound 99.9808%) | statistical, protocol fixed beforehand |
| Repeated | 999,844 of another 1,000,000; bound 99.9822% | statistical, protocol fixed beforehand |
| Sharper | Both samples with later work of any kind: **1,999,944 won, 20 lost, 36 undecided; bound 99.9965%** | statistical, exploratory, see below |
| Lower side | **At least 1.0365 × 10⁻⁶ of all deals cannot be won** | theorem with exact computation, no sample |
| Lower side | about 3.3 per million are lost already by one simple argument (3,338 of a billion; 95% interval 3.23 to 3.45) | statistical, each case proved |

- *Why the sharper bound is valid.* The deals were drawn before any search. A win is a move list replayed by independent programs, a loss is a proof, and every undecided deal counts as not won. The interval depends only on the number of wins, not on how they were found. It says nothing about the frozen program, whose rate is in the first row.
- *What is not known.* The true share of lost deals lies between about 1 and 38 per million, with a strong sign from the billion-deal screen that it is above 3. The 42 undecided deals are not estimates of anything. Many deals that once looked hopeless were won later.
- Current counts: `reports/combined.md`, generated from the stored evidence.

## 3. Mathematics

Full text with proofs: **`blocking_theory.md`**. Other proofs: `proofs.md`, `descending_theorem.md`, `exact_search.md`.

**Blocking certificates.** Give every card a stage before which it is claimed not to move. Three local conditions on the cards that are locked at each stage imply that no column can ever be emptied and no run completed. Results, for generalized Spider with R ranks, M cards per rank (m per suit), C columns, L layout cards:

1. *Soundness* (theorem 1).
2. *Rank sets* (theorem 2). The set of ranks in which the columns end contains no two neighbours. If L ≥ 2C - 1 and C ≥ 2m, every such set S with ⌈C/M⌉ ≤ |S| ≤ C occurs. In standard Spider these are 596 of 609 sets.
3. *Six non-king ranks can be necessary*, and more are impossible (theorem 3).
4. *Order structure* (theorems 4, 5). The certificates of a deal form a join-semilattice under the maximum, card by card. A simple unlocking algorithm finds the greatest one or shows that there is none.
5. *Equivalence* (theorem 6) with the order rule, the fast test used on the billion deals.
6. *Exact probabilities* (theorems 8 to 11) for locks with at most one temporary rank. This gives the bound 1.0365 × 10⁻⁶.

**Winning from simple positions.** With an empty stock and one empty column, any position whose columns all descend strictly in rank can be won, whatever the suits (descending theorem), with extensions to some inversions.

**Exact search.** Lost deals beyond the reach of certificates were settled by listing all play. Positions are compared in full, never by hash value alone, and only positions condemned by a proved certificate are dropped. Example: deal 990676 can empty a column and is still lost (87,427 positions). The losses of this kind were confirmed by a second program in C, written from the rules.

| Statement | Written proof | Computation needed |
|---|---|---|
| Certificates: soundness, rank sets, order structure, equivalence | yes | no |
| Six ranks necessary | yes | one deal, checkable by hand |
| Exact probabilities | yes | integer arithmetic, one overlap term in floating point |
| Descending theorem | yes | no |
| Individual lost deals by listing | - | yes, two programs |

## 4. Algorithms and what they achieved

The bulk was won by beam search on a GPU. The interest is in the last 0.03%: 319 deals left open by the two frozen studies, 36 today.

| Method, one thread, 60 s per deal | 73 fresh hard deals | 42 deals that beams had missed at every width |
|---|---:|---:|
| beam of growing width | 39 | 0 |
| archive of position types | 68 | 3 |
| quality-diversity | 67 | 13 |
| beams from random early positions | 59 | 13 |
| at least one | 71 | 21 |

- The second column favours methods that were not used to define it.
- The methods complement each other. No single one dominates.

**Where does search fail?** (`reports/early-starts/`, exploratory)

- *Early.* Along known winning lines, a beam of width 8,000 succeeds from 10% of the positions after 1 to 10 moves and from 72% after 51 to 60.
- *The evaluation is weak there.* Among positions of one deal after the third stock row, a winning start is rated above a losing one with probability only 0.55.
- *Choosing the best-rated starts reduces coverage.* 200 best-rated starts win 76 of 115 deals, 200 random ones 86, although each best-rated start wins more often (17.6% against 13.4%). The best-rated positions crowd together and share their fate. No mixture of the two did better than random starts alone.
- *Validated on 300 fresh hard deals, protocol fixed beforehand* (`validation.md`). Best-rated starts win 258 deals, random ones 275 (p = 0.003 after correction). Neighbours of one start win 238 (p < 0.0001). The rule tuned on the exploratory deals wins 277 and is not shown to beat random (p = 0.79). What matters is that the starts are spread out.

## 5. Errors found on the way

Listed because they show which checks worked.

- **The first theorem on blocking certificates was false as stated**, by an imprecise definition. It surfaced while proving the equivalence with the order rule. No loss rested on it (`blocking_sets.md`).
- A search started after a completed run could not report a win. A reviewer's replay of a stored line showed it; an invariant on the number of cards now guards it (`reports/completed-run-bug/`).
- The first proof of the descending theorem ignored runs that complete early. Found by a reviewer; the statement stands.
- Tests on won deals alone did not detect the first error, because certificates hardly ever apply there. Altered losses do.

## 6. Open problems

1. *Close the gap* between 1 and 38 per million by proof, or at least give a non-trivial upper bound for the probability of a blocking certificate.
2. *Certificates after the first empty column.* The present ones exclude any event. A natural notion of certificate for play with empty columns would settle more deals.
3. *Realization* of rank sets for L < 2C - 1, where obstructions exist.
4. *Exact counts* with two temporary ranks or with covered cards from the stock.
5. *Are three empty columns with an empty stock always enough?* No counterexample is known, and no proof.
6. *Complexity.* Generalized Spider is NP-complete (Stern 2011). What about deciding whether an event is possible at all?
7. *The 42 undecided deals* (15 primary, 27 replication).
8. *Search.* A choice of early positions that is better than random at equal cost.

## 7. Checking the work

`reproduce.md` has the commands. A quick start: `tests/test_gblocking.py` (theory, seconds), `tests/test_blocking.py` (losses), `tools/recount.sh` (all counts from the stored lines). The frozen studies are under `reports/research-main/` and `reports/replication-main/` and have not been changed since they were finished.
