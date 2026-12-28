# Research summary

Four-suit Spider with every card known in advance, ruleset `spider4-strict-v1`. State of 2026-12-27.
Not peer reviewed. The proofs were written by an AI assistant and tested by programs; no mathematician has reviewed them and none is formally verified.

## 1. Verified statistical bounds

| Sample | Deals | Won | Proven lost | Unknown | One-sided 95% lower bound, winnable |
|---|---:|---:|---:|---:|---:|
| Primary, **frozen** | 1,000,000 | 999,831 | 3 | 166 | **99.9808%** |
| Replication, **frozen** | 1,000,000 | 999,844 | 3 | 153 | **99.9822%** |
| Primary, with exploratory work | 1,000,000 | 999,972 | 11 | 17 | 99.9961% |
| Replication, with exploratory work | 1,000,000 | 999,958 | 7 | 35 | 99.9945% |
| Both, with exploratory work | 2,000,000 | 1,999,930 | 18 | 52 | 99.9957% |

Counts of the exploratory rows change as work goes on; `reports/combined.md` is generated from the stored evidence and is authoritative.

- Every win is a stored move list, replayed by programs that share no code with the search.
- The frozen rows measure a fixed program. The others classify the same fixed samples further with any method that worked. The bounds stay valid, because the deals were drawn beforehand and unknown deals count as not won. They say nothing about the frozen solver.
- The five rows are not five independent results.
- For the two samples together, 99.995% would need 1,999,917 wins. This is reached, with exploratory work.

**From below, by proof.** A random deal cannot be won with probability at least 1.0365 per million: an exact count of two simple families of lost deals (`docs/blocking_theory.md`, theorem 11). No sample is involved.

**From below, by sample.** On a separate billion deals the order rule proves 3,338 lost from the first position alone: 3.34 per million (95% interval 3.23 to 3.45). So the share of deals that cannot be won is at least about 3 per million.
**From above**, the primary sample allows at most about 39 per million. Where the truth lies between is unknown. The number of unknown deals is not an estimate of it.

## 2. Algorithms

| Contribution | Measured effect | Limits |
|---|---|---|
| Beam search on the GPU, widths up to a million | carried both million-deal studies | misses deals that need a temporary step back |
| Search from milestone lines (first empty column, first run) with GPU beams | most of the exploratory wins | needs a line to start from |
| Archive search, positions kept in cells | 68 of 73 fresh hard deals in 60 s on one thread; the beam 39 | 3 of the 42 hardest solved primary deals |
| Quality-diversity search (`reports/quality-diversity/`) | 67 of 73 of the same fresh deals; **13 of those 42** | equal to the archive search on ordinary hard deals. The advantage on the hardest ones comes from one seed and from a set the archive search had already failed on |
| Dropping positions that are provably dead | shows that the ends of most stored lines of open deals are lost | little effect inside the quality-diversity search |

**Quality-diversity search on the open deals:** seed 1 won 10 of 82 deals with 300 s each. Seed 2 won 8 of 72, some of them also won by other methods in the meantime.

**Negative results.**
- Deal 363814: valuing empty columns more did not change the outcome of any of 189 starts, valuing runs less made it worse. The position when the fourth stock row is dealt decides (`reports/open72/README.md`).
- The stronger finishing theorem hardly helps a real search (`docs/descending_theorem.md`).
- On 40 design deals the parts of the quality-diversity search could not be told apart reliably.

## 3. Mathematics

| Result | Statement | Support |
|---|---|---|
| Structural certificate | bounds the cards that can move before the first empty column or completed run; if neither can happen, the deal is lost | written proof; three programs |
| **Order rule** | face-down cards leave a column one at a time, which sharpens the certificate | written proof; two programs; no won deal condemned among 2,000,000, no error on 25.3 million positions of small games |
| **Blocking certificates** (`docs/blocking_theory.md`) | a short reason for a loss that a person can check; equivalent to the order rule; closed under maximum; exactly 596 rank sets are possible | written proofs, one definition corrected on 2026-12-27; all play listed in small games |
| Support certificate | a relaxed game that counts cards by rank and proves positions lost, also after empty columns | written proof; compared with the truth on 92.6 million positions |
| **Listing through events** | all legal play, dropping only positions condemned by a certificate; full keys, no hashing | two programs, in C++ and C |
| **Descending theorem** | stock used up, one empty column, every column strictly descending in rank: the game can be won. Gaps, mixed suits and face-down cards allowed | written proof, corrected after a review (Lemma R); 2.4 million positions played out |
| Corollaries 1 and 2 | the same with some inversions, if there are more empty columns | written proof; 5.4 million positions |

Deals settled by these methods in this phase:

- **266265**: lost, by the order rule on its first position. No 3 is ever uncovered, so no 2 ever moves. This is the deal that had no line to an empty column; it cannot have one.
- **300092**: lost, by listing all play. No column can be emptied and no run completed.
- **990676**: lost, although a column can be emptied. 87,427 positions.

Proofs about a *position* on a line do not prove the *deal* lost. 363814 is lost from move 25 of its first-column line and from move 68 of its two-run line, but the deal is open.

## 4. Errors found and corrected

- A search started after a completed run could not report a win. No loss proof was affected. Now guarded by a count of every card (`reports/completed-run-bug/`).
- The written proof of the finishing theorem ignored runs that complete early. A reviewer found it; the statement stands.
- The archive program could crash after that repair. Its published wins stand.
- The certificates treated face-down cards too generously. That was safe, only weaker; correcting it gave the order rule.
- The first definition of blocking certificates was unsound. Found while proving the equivalence with the order rule; no loss rested on it (`docs/blocking_sets.md`).

## 5. Open problems

1. 17 primary and 35 replication deals are undecided. Failed searches are no evidence that they are lost.
2. The true share of deals that cannot be won, between about 3 and 39 per million.
3. A natural deal that can empty two columns or complete a run and still cannot be won. Only constructed ones are known.
4. Whether three empty columns without stock are always enough. The theorems cover special cases only.
5. A certificate that uses suits, not only ranks, once columns can be emptied. The remaining deals seem to need it, or far larger listings.
6. Review of the proofs by a mathematician, and a formal proof of the certificates in a proof assistant.
7. A confirmation of the quality-diversity result on new very hard deals with several seeds.
