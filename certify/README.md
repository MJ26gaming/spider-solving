# Certificates

| File | Purpose |
|---|---|
| `wincheck.py` | checks winning lines; standard library only |
| `losscheck.c` | checks loss certificates; C99, standard library only, about 290 lines |
| `winless.c` | proves that a deal cannot be won, from the deck alone; follows all play, also after emptied columns; C99, standard library only |
| `losses/*.cert` | certificates for the eight proven losses of the primary million (7.8 MB) |

    cc -O2 -std=c99 -o losscheck losscheck.c
    ./losscheck losses/459237.cert
    seq 0 119 | xargs -P 8 -I{} ./losscheck -p {}/120 losses/711114.cert      # the largest, 28 s on five cores

## What a loss certificate is

A list of positions for the start of each stock stage. The checker shows, one listed position at a time, that all legal play from it stays inside the stage, meets no event (or no win), and leaves
the stage only into listed positions or into positions the stuck rule condemns. Induction over the stages gives the proof; the header of `losscheck.c` states it in full.

- **The list is only a hint.** Positions inside a stage are recomputed, so the proof for 711114 needs 24,317 listed positions rather than 19.9 million. A missing, damaged or invented entry can make the check fail but cannot make a wrong claim pass.
- **Claims.** `no-event`: no column can ever be emptied and no run completed, therefore no win. `no-win`: weaker, allows events. The eight files claim `no-event`.
- **What must be trusted:** the stuck rule (proof in `docs/proofs.md`), 40 lines of move generation, the C compiler.
- **What need not be trusted:** the search programs, the search heuristics, the certificate files.

`tests/test_certificates.py` runs 444 cases under address and undefined-behaviour sanitizers: omitted successors, damaged and unreadable positions, stages missing or swapped, wrong decks, and false claims about 300 deals that can be won.
`python/spiderlab/checkloss.py` remains as a second, older path that needs no certificate.

## Certificate for constructed deals

Deals of the "dead stock" kind need no list: `python/spiderlab/deadstock.py` checks the conditions of the lemma directly from the deck.

`losses-supply/` holds certificates that need the second rule (`-s LIMIT`, explained in the header of `losscheck.c` and in `docs/proofs.md`). Their last stage would be too long to list; the program walks into it and condemns every position there by itself.

    seq 0 287 | xargs -P 8 -I{} ./losscheck -s 20000 -p {}/288 losses-supply/300092.cert      # hours of processor time

The proof is complete only if all 288 parts accept. A full run accepted all 288 parts (`reports/open72/losscheck_300092.txt`). A second program, `tools/firstevent.cpp`, reached the same result with a different rule for the last stage (`reports/open72/exact_300092.txt`), so the deal counts as proven lost.
