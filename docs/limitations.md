# Known limitations

**The population.** Results are for uniformly random orderings from two generators implemented here, under `spider4-strict-v1`, with every card known to the player.
Real play hides cards, so a player's chance of winning is much lower. Commercial games may choose their deals.

**The rules matter.** Completed runs leave at once, a row needs ten occupied columns, and only suited runs move as a unit. Under other rules the numbers differ.

**Unknown is unknown.** The unresolved deals are not evidence of loss. Many failed searches prove nothing: 93 deals of the primary study resisted a beam of one million and were still won later.

**What the loss proofs rest on.** Written arguments, checked by tests and by independently written programs. They are not formal proofs in a proof assistant.
The structural rule has three implementations (C++, Python, C). The support rule has two (C++, Python).
One natural lost deal that can empty a column, 5793627660, was also settled by listing all 509 million positions with no pruning rule. The proofs for the other four still rely on the support rule.

**Independence.** The programs that check each other were written in the same project with the same AI assistant. They share no code but could share a misunderstanding of the rules. Agreement with 40,508 published
solutions of another solver (plspider) limits that risk for the rules of play, not for the proofs.

**Reproducibility.** Deals and proofs reproduce exactly. GPU searches do not reproduce bit for bit: which hard deals get solved can change slightly between runs. Every win is stored and can be replayed.

**Resource figures.** Other analysis ran on the CPU beside both million-deal runs, so their wall times are not clean benchmarks. CPU and whole-system energy could not be measured.

**Selection.** The five natural lost deals come from a set chosen for a late first event. They give existence, not frequency.
