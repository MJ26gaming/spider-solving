"""python reports/phase3/build.py DB : writes report.md, STATUS numbers come from the same dictionary."""
import collections, csv, pathlib, sys
HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "python"))
from spiderlab import db, stats
rows = list(csv.DictReader(open(HERE / "unresolved_deals.csv")))
con = db.connect(sys.argv[1], True)
N = 1_000_000
k0 = con.execute("SELECT COUNT(*) FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.name='research-main' AND a.status='SOLVED'").fetchone()[0]
later = sum(r["class"].startswith("won later") for r in rows); lost = sum(r["class"].startswith("proven") for r in rows); op = [r for r in rows if r["class"] == "open"]
k1, l0, l1 = k0 + later, 3, lost
assert k0 + len(rows) == N and later + lost + len(op) == len(rows)
P = lambda x: f"{x:.4%}"
def table(k, l):
    return [P(k / N), f"{N - k - l}", P(stats.lower_bound(k, N)), P(stats.lower_bound(k, N, .99)), f"{stats.upper_bound(N - l, N):.5%}", f"{P(stats.lower_bound(k, N, .975))} to {stats.upper_bound(N - l, N, .975):.5%}"]
A, B = table(k0, l0), table(k1, l1)
never = sum(r["most_empty_columns_seen"] == "0" for r in op); one = sum(r["most_empty_columns_seen"] == "1" for r in op); late = sum(r["earliest_stage_found"] in "45" and r["earliest_stage_found"] != "" for r in op)
ids = {r["index"]: r for r in rows if r["class"].startswith("proven")}
t = f"""# How often can four-suit Spider be won? Results of the primary study

Rules `spider4-strict-v1`, perfect information, one million random deals fixed before the first was generated.

## Result

| | Frozen study | With later work on the same deals (exploratory) |
|---|---:|---:|
| Deals | 1,000,000 | 1,000,000 |
| Verified winning | {k0:,} | {k1:,} |
| Proven unwinnable | {l0} | {l1} |
| Unknown | {A[1]} | {B[1]} |
| Verified win rate | {A[0]} | {B[0]} |
| One-sided 95% lower bound | **{A[2]}** | {B[2]} |
| One-sided 99% lower bound | {A[3]} | {B[3]} |
| One-sided 95% upper bound, from proven losses | {A[4]} | {B[4]} |
| Simultaneous 95% interval | {A[5]} | {B[5]} |

- **The claim "over 99.9% of deals are winnable" now holds with a wide margin** for these rules.
- **Some deals cannot be won.** Eight in this sample are proven lost.
- The true rate lies between the two bounds. The {B[1]} unknown deals are not evidence of losses.
- Every win was replayed by a separately written Python checker on a deck regenerated from its index: {k0:,} from the study, {later} later, none invalid.
- The later work is valid for the bounds, because it classifies a sample that was already fixed. It says nothing about the frozen solver's strength.

Full tables, figures and all solver costs: [`../research-main/report.md`](../research-main/report.md). The run took 2.65 h and 0.70 kWh of GPU energy (sensor reading; CPU energy could not be measured).

**One resource note.** The study's solver process used at most 0.16 GiB of system memory. The whole machine peaked at 26.2 GiB in use while my own proof searches ran beside it. How much of that was the project's was not logged,
so I cannot show that the 24 GiB project limit was respected at that peak.

## Are unwinnable deals those where no column can be emptied?

**For every loss proven so far, yes, but that is partly circular:** all proof methods here work by showing exactly that. What the data supports beyond that:

1. **Difficulty follows the first empty column.** Deals won by the narrowest beam open one after 0.4 stock deals on average, those that needed a beam of a million after 3.4.
   The *proven minimum* rises in the same way, 0.2 to 1.9, so this is a property of the deals and not only of the solver.
2. **Most open deals can empty a column.** Only {never} of the {len(op)} open deals have never been seen to. In {late} the earliest seen comes after the fourth or fifth stock deal, when nothing or little is left to deal, and in {one} no search ever had two empty at once.
3. So there may be a second kind of loss: **a column opens too late to be useful.** No deal of this kind is proven lost, because no method here can prove it.

![Stock deals before the first empty column, and placeable cards](mechanism.png)

Hard deals also offer fewer legal placements in the cards they deal: 24.0 cards over the initial tops and five stock rows could sit on another card of the same row in easy deals, 18 to 19 in the hardest.
The averages differ clearly, the groups overlap widely, and this is an association found after the fact.

## New: proving losses by enumerating play up to the first empty column

If no legal play ever empties a column or completes a run, the deal is lost. For some deals all such play can be listed completely, because each stock row
kills most branches: any position the structural rule condemns is dropped at once.

| Deal | Rule | Positions listed | Separate Python check |
|---|---|---:|---|
| 28522, 493329, 633128 | structural | none | confirmed |
| 459237 | enumeration | 5 | confirmed |
| 813942 | enumeration | 110,581 | confirmed |
| 386143 | enumeration | 395,830 | confirmed |
| 210173 | enumeration | 2,579,419 | confirmed |
| 711114 | enumeration | 19,861,139 | confirmed |

Deal 459237 can be checked by hand: only 15 positions are ever reachable, and every one is stuck once the first stock row is dealt.

Checks on the method: the Python checker shares no code with the C++ program. Run on the 1,690 hardest wins of the study (limit 400,000 positions), the enumerator never claimed a loss and never placed the first event later than the
winning line does (315 runs finished, in 271 the line opens a column at the earliest possible stage). The Python version of the rule agreed with an older one on 1,048 deals made by swapping cards of lost deals, and condemned none of
8,687 positions on winning lines. The argument is written, not formally verified (`docs/proofs.md`).

**Consequence for the structural rate.** The structural rule alone condemns 783 of 300 million random deals, 2.6 per million. Here enumeration adds five to its three. Losses are therefore more common than the structural rate suggests; five deals are too few for a precise figure.

## Which search helps on hard deals

| Method on the deals the frozen run left | Wins |
|---|---:|
| Second beam of width 1,000,000, 169 deals, 6 min GPU | 2 |
| Archive search, 45 s per deal on two CPU threads, 166 deals | 64 |
| Archive search, 120 s, other settings, 97 deals | {{A2}} |

The archive search splits the goal: explore widely, few positions per arrangement of ranks, until a column opens, then run small beams from many different such positions. Aiming at the first empty column directly also helps: a dedicated search
opened 7 of 15 deals where the archive had not. Two empty columns at once, finishing a first run or uncovering everything were recorded for each deal but not tried as separate goals.
The longer second pass still won a quarter of what the first left, so more time would probably win more; that is a reason not to read the unknown deals as losses.

## The other questions

| Question | Answer | Details |
|---|---|---|
| Does the game family behind the old 99.9% figure shuffle unfairly? | No sign of it: 1.05 times the uniform rate of structural losses (95% 0.95 to 1.16). Two losses among its first 32,000 games had a 0.3% chance and look like luck; the question was asked after seeing them. | `../shuffle/origin.md` |
| Where does GPU time go? | 75 to 81% is evaluating positions at widths from 2,000. At width 200 a clearing step took 39%; batching it makes that stage 1.64 times faster (branch only). | `../gpu-profile/report.md` |
| What would a billion-deal structural screen cost? | About 2 minutes on the CPU (estimate). The GPU version agrees but is slower. | `../structural-scale/report.md` |

## Evidence by kind

| Statement | Kind |
|---|---|
| Win counts | Each win is a certificate, checked by two programs |
| Three structural losses | Written proof of the rule; certificate recomputed by a separate program; rule compared with brute force on small games |
| Five enumerated losses | The same rule plus complete listing by two separate programs |
| Bounds | Exact binomial, assuming the SHA-256 shuffle behaves as uniform (tested, not proven) |
| "First column late means hard" | Observed association on a million deals |
| Fate of the {B[1]} open deals | **Unknown** |

## Not done

SAT/SMT and constraint solving, symbolic or disk-based search, partial-order reduction, matching (Hall) conditions beyond the counting in the capacity rule, and strongly connected components. Enumeration made faster progress first.
Machine-readable proof files for the enumerated losses are not stored; both programs regenerate them (22 s and 7 min for the largest). Replication has not been run and its dataset is untouched.

## Recommended next steps

1. **Run the replication** with the frozen program: about 2.7 h of GPU time. It is the only test of the main result on fresh deals.
2. **Prove losses after the first empty column.** That is now the main gap: extend the enumeration through the first event for deals where it can only happen after the last stock deal, when no new cards arrive.
3. **Apply the enumeration to random `explore` deals** the beams cannot solve, for a rate of provable losses beyond the structural one.
4. The billion-deal structural screen (2 minutes) if a tighter structural rate is wanted. It does not narrow the main gap.
5. For a future frozen version: batched clearing, and the archive search as last stage in place of the widest beams.

## Files

- `unresolved_deals.csv`: all {len(rows)} deals the frozen run left open, with class, bounds, search extremes, positions per stage, card features and deck. "Positions" counts those not proven stuck, a lower bound where enumeration hit its limit.
- `unresolved.md`: tables behind the statements above.
- `blocked.txt`: earliest stage at which a column could open, per deal, and for the structural losses every card that can never move.
- `enumeration.txt`, `enumeration_controls.txt`: raw output for the open deals and for the 1,690 known wins.
- `../research-main/first_event.csv`: when each of the {k0:,} winning lines first opens a column.
"""
a2 = con.execute("SELECT SUM(status='SOLVED'),COUNT(*) FROM attempts a JOIN experiments e ON e.id=a.experiment WHERE e.name='research-archive-2'").fetchone()
(HERE / "report.md").write_text(t.replace("{A2}", f"{a2[0]}" + ("" if a2[1] == 97 else f" of {a2[1]} so far")))
print(*A, sep=" | "); print(*B, sep=" | ")
