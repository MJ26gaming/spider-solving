# Literature and prior solvers

Reviewed 2026-12-26. "Read" means the primary source was fetched and read; "search summary only"
means the claim comes from a search engine's digest and has not been checked.

## Where ">99.9% winnable" comes from

**plspider** (Tranzoa, 2004-2020; read, including its full results archive).
<https://www.tranzoa.net/~alex/plspider.htm>

- Claim: 31,998 of 32,000 deals won (99.994%).
- Deals: game numbers 1-32000 of the Microsoft FreeCell LCG extended to two decks. This is one fixed,
  small pseudo-random family, not independent uniform samples of 104-card shuffles.
- Information: perfect information (hidden cards and stock known).
- Budget: about a minute for a typical deal on a 2.6 GHz laptop; hours and hand tuning for the hardest.
  Several deals were won by people (Schamschula, Stierlin), the last (10957) in 2020.
- Remaining deals: 1748 and 14934, argued informally to be unwinnable. The author's own guess of the
  unwinnable rate moved from 1 in 3,000 to 1 in 10,000.
- Rule difference found here: plspider logs removal of a finished sequence as an explicit, optional
  move. We replayed all 40,508 published wins with two independent programs. All are valid if removal is
  optional, covering exactly 31,998 games. Under automatic removal (this project's rules) 40,066 are
  valid, covering **31,715** games. The other 283 games are documented only by lines that exploit the
  relaxed rule. That does not show those deals are unwinnable under strict rules.
  Reproduce: `python -m spiderlab.plspider_check build/spider plspider.txt`.

**Blake and Gent, "The Winnability of Klondike Solitaire and Many Other Patience Games"**
(arXiv:1906.12314v5, JAIR; read, Spider rows of the tables). General depth-first solver, Solvitaire.

- Own Spider experiment: 10,000 random deals: 9,731 won, 0 proven unwinnable, 269 unresolved.
  Their 95% interval is 98.487% +/- 1.513% (unresolved deals counted both ways).
- Their "best other" figure, 99.9886% +/- 0.0114%, is computed from the plspider result above. It is not
  independent confirmation.
- They state it is very likely that almost all unresolved Spider instances are winnable, but do not prove it.
- Related single-deck results: Spiderette 99.620% +/- 0.018%, Will o' the Wisp 99.9240% +/- 0.0027%,
  Simple Simon 974,476 of 1,000,000 won with 57 unresolved.

So before this project the evidence was: one fixed set of 32,000 LCG deals with heavy per-deal effort, and
one independent random sample that establishes only about 97%. ">99.9% of random deals" was plausible but
not established by an independent uniform sample.

## Complexity

Stern, "Spider Solitaire is NP-Complete", arXiv:1110.1052 (abstract and search summary): generalised Spider
is NP-complete by reduction from 3SAT. This says nothing about typical 104-card deals.

## Blocked deals in other games

Read in part on 2026-12-27; details in `blocking_theory.md`, section 9.

- J. de Ruiter, "Counting classes of Klondike Solitaire configurations", Leiden, Internal Report 2012-9: exact counts of unplayable and of certain blocked Klondike deals.
- Dang, Gent, Nightingale, Ulrich-Oltean, Waller, "Constraint Models for Relaxed Klondike Variants", ModRef 2024: blocking sets, a stage for the first move of each card, more than 70% of the impossible Klondike layouts proved unwinnable by relaxed models.

Our blocking certificates for Spider follow the same basic idea. They were written before we knew these texts.

## Other figures in circulation

- Wikipedia: "about 1 in 3 games", which refers to human play, not perfect-information winnability.
- Several game sites (search summary only) report solver rates of 43.6%, 50.3% (of 1,000) and 92.1%
  (1,048 of 1,138). These are solver success rates at unknown budgets: lower bounds, not estimates of winnability.
- Human win rates of roughly 6-10% are also quoted as if they were winnability. They are not.

## Open-source solvers

| Project | Licence | Notes |
|---|---|---|
| KDE KPatience `spidersolver2.cpp` (read in part) | GPL-2.0-or-later | Solver used by the eventual integration target. Its `newCards()` does **not** require all columns to be filled, unlike our ruleset |
| Solvitaire | see its repository | General DFS, complete search |
| plspider | no source, freeware binary | Published results used here as test data |
| elduroentodo/spider-solitaire-solver (README read) | none stated | Stage-wise beam search for one fixed deal |
| benb10, deltam | MIT | Small projects, not evaluated |
| PySolFC (rules read) | GPL-3.0 | `Spider.canDealCards` requires every row to be non-empty, as we do |

No code was copied from any of these. Beam search per stock stage is a known technique (also used by the
elduroentodo project); the implementation here is original.

## Rule comparison

| Point | This project | PySolFC | KPatience | plspider |
|---|---|---|---|---|
| Deal with an empty column | forbidden | forbidden | allowed | forbidden (all logged wins comply) |
| Finished sequence | removed at once | player or automatic drop | removed at once | optional explicit removal |
| Six-card columns | first four | layout differs | first four | columns 1, 4, 7, 10 |

The strict choices can only make a deal harder, so a win found here is also a win under the relaxed rules.
Six-card column placement is a relabelling and does not affect probabilities.
