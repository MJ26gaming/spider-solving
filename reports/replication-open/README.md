# The 153 deals left open by the replication

**Exploratory.** The frozen replication stays as published in `reports/replication-main/`; its database is read-only and was not touched. These numbers must not be mixed with the preregistered comparison: the methods here were developed on the primary study.

<!-- table -->
| | Won | Proven lost | Unknown |
|---|---:|---:|---:|
| Frozen replication | 999,844 | 3 | 153 |
| With this exploratory work | 999,975 | 9 | 16 |

Won (131): 2894, 12591, 16621, 33479, 49722, 60148, 62899, 65923, 88276, 92383, 111386, 130011, 130886, 132579, 140557, 150631, 153107, 167936, 170526, 174186, 177523, 208279, 230614, 236746, 288734, 298753, 301926, 305276, 311152, 311688, 322718, 325532, 326613, 328722, 332835, 332851, 344287, 349095, 352260, 354244, 354960, 355476, 384208, 384704, 385736, 387150, 394820, 403924, 417233, 420136, 426671, 427914, 432984, 435215, 437837, 445711, 457179, 469102, 476625, 480669, 485151, 514886, 523592, 526374, 543105, 552938, 557521, 561690, 572506, 573752, 587209, 593130, 599866, 601058, 609779, 611903, 634751, 637769, 641886, 648548, 652256, 655848, 660826, 681466, 694997, 698924, 700492, 712464, 721373, 729133, 732706, 750054, 755843, 766034, 769978, 773794, 781980, 784857, 788646, 793619, 811284, 820323, 820409, 824223, 830926, 859672, 860919, 878265, 885494, 885840, 891706, 895968, 898329, 899397, 905365, 906594, 906763, 918627, 922319, 926363, 928505, 929138, 935034, 942307, 944774, 948832, 952689, 954723, 961584, 975517, 981343.
Proven lost (6): 94195, 188191, 209658, 251408, 280257, 988922.
Deals of the 153 with a stored line to a first empty column: 145; to a completed run: 133. Every win passes both.
<!-- end -->

## Methods, in order

1. `tools/miles.cpp`, width 1,000, looking for milestones (`runs/miles1000.txt`).
2. GPU beams of width 20,000 from every position along those lines, from the third stock row on (3,335 starts, 78 deals, 200 s), then from the second (614 starts, 62 deals, 38 s): `runs/gpu20000.txt`, `runs/gpu20000_b.txt`.
3. Exact listing up to the first event (`tools/firstevent.cpp`, at most 3,000,000 positions per block and per next stage, 120 s) for the 70 deals without a known empty column or completed run: `firstevent.txt`. `LIMIT` and `TIME` mean nothing is known.

4. The repaired archive search, 120 s on four threads for each of the 129 deals then open (`runs/archive.txt`): 57 won.
5. GPU beams of width 20,000 from its milestone lines, 6,955 starts, 359 s (`runs/gpu20000_c.txt`): 14 more.

6. The support certificate removed the provably dead positions along the milestone lines of the deals still open (407 of 5,339); beams of width 60,000 from the others, 3,869 starts, 495 s (`runs/gpu60000.txt`): 3 more.
7. Quality-diversity search, 300 s on one thread for each open deal, two seeds (`runs/qd300_s1.txt`, `reports/quality-diversity/`).
8. GPU beams of width 8,000 from random early positions (`runs/early_random.txt`, `reports/early-starts/`).

## Losses

**209658** (added later) is lost by a complete listing: 5,031,657 positions, 49 s; no position after the last stock row survives the support certificate with the order rule (`exact_209658.txt`). `certify/winless.c` accepts all 32 parts (`winless_209658.txt`).

**94195** (added later) is lost by a complete listing: 4,276,582 positions, 669 s; no position after the last stock row survives (`exact_94195.txt`). `certify/winless.c` accepts all 64 parts (`winless_94195.txt`).

**251408** (added later) is lost by a complete listing: 107,460 positions, 53 s; no position after the fourth stock row survives (`exact_251408.txt`). `certify/winless.c` accepts all 64 parts (`winless_251408.txt`). Earlier runs missed it because they tested positions only after the last row, or with a smaller limit per test.

### The first three

In each no column can ever be emptied and no run completed. The frozen structural rule had not seen them, because it judges only the first position.

| Deal | Positions walked | Checked by |
|---|---:|---|
| 188191 | 164 | two C++ listings, Python (`checkloss.py`), C (`certify/losscheck.c`) |
| 988922 | 1,812 | the same |
| 280257 | 51,773,543 | two C++ listings, C (`losscheck_280257.txt`, all 120 parts). Too long for the Python program |

The C++ programs share the board code; the C and Python programs share no code with them or with each other. All four use the same structural rule (`docs/proofs.md`). Certificates: `certify/losses-replication/`; that of 280257 (75 MB) is not in Git. To make it again:

    build/enumerate 60000000 6 0 FOLDER < deal.txt        # about 6 GB of memory, 26 s; sha256 1e218b65e9dbddddccc790c58a18839606ba4948e69aa2f5de36569df529c6c7
    seq 0 119 | xargs -P 9 -I{} ./losscheck -p {}/120 FOLDER/280257.cert      # 23 s

Of the 70 deals listed, 3 are lost, 5 can reach an event, 61 hit a size limit and 1 the time limit.

`wins.txt` holds the winning lines for `certify/wincheck.py`; `open_now.txt` the deals still undecided.
