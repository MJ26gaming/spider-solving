# Open questions and conjectures

**Unproven.** Nothing on this page is a result.

- Can the 41 open deals of the primary study be won? Many failed searches are not evidence that they cannot.
- What is the true share of unwinnable deals? Proven losses give a lower bound of a few per million; undecided deals leave the upper bound tens of times higher.
- Is there a *natural* deal that can have two empty columns, complete a run, or turn up every card, and still cannot be won? Only constructed ones are known.
- How common are deals that can empty a column but not win? Five are known, from a search aimed at them. Their frequency is not estimated.
- Can every position with three empty columns and no stock be won? `descending_theorem.md` proves only special cases.
- Of the 72 deals once open, three had a stored line to three empty columns that was not itself a win (135347, 275127, 343992). All three are won now. Three deals are too few for a rule. (All 31 won deals have such a line, but that is no evidence: every win empties all columns.)
- Observed, not explained: each further stock row needed before the first possible empty column or run makes a deal about eight times rarer.
- Can the support rule be strengthened by tracking suits, so that it decides deals with more room?
- The abstract game of the support rule has a bounded number of steps. SAT or constraint solvers might settle deals there; not tried.
- A formal proof of the structural and support rules in a proof assistant is missing.
