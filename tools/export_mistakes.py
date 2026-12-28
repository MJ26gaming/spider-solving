"""Dataset of decisive mistakes: python tools/export_mistakes.py OUTDIR SET=WINS:ROWS:CHECK ...   (rows of tools/mistakes, second proofs of tools/check_pairs.py)
OUTDIR/lines_SET.txt       "id deck winning line"
OUTDIR/mistakes_SET.csv.gz one row per decisive mistake: before = position after the first AT moves of the line (won by the rest of the line); after = the same and then LOSING_MOVE (proved lost).
Rows without a second proof are left out. Everything can be rebuilt from deck and moves; no position is stored twice."""
import csv
import gzip
import io
import pathlib
import sys

out = pathlib.Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
F = ["rows", "runs", "face_down", "empty", "legal", "deal", "cards", "rank", "same_suit", "mixed", "to_empty", "turns_card", "completes_run", "lifts_dealt", "covers_only_open", "leaves_rank"]
for a in sys.argv[2:]:
    name, rest = a.split("=")
    wins, rows, check = rest.split(":")
    ok = {tuple(l.split("\t")[:3]) for l in open(check) if l.rstrip("\n").endswith("\tACCEPTED")}
    line = {l.split()[0]: l.split()[2:] for l in open(wins)}
    f = open(rows)
    head = f.readline().rstrip("\n").split("\t")
    buf, n, left, deals, done = io.StringIO(), 0, 0, set(), set()
    w = csv.writer(buf, lineterminator="\n")
    w.writerow(["id", "at", "losing_move", "winning_move", "proof"] + F)
    for l in f:
        x = l.rstrip("\n").split("\t")
        if x[0].startswith("DONE "):
            done.add(x[0][5:])
        if len(x) != len(head) or x[3] != "LOST":
            continue
        d = dict(zip(head, x))
        if (d["id"], d["at"], d["move"]) not in ok:
            left += 1
            continue
        w.writerow([d["id"], d["at"], d["move"], line[d["id"]][int(d["at"])], d["how"]] + [d[k] for k in F])
        n += 1
        deals.add(d["id"])
    (out / f"mistakes_{name}.csv.gz").write_bytes(gzip.compress(buf.getvalue().encode(), 9, mtime=0))
    with open(out / f"lines_{name}.txt", "w") as g:
        g.writelines(l for l in open(wins) if l.split()[0] in done)
    # pairs: from the same position one successor with a win and one proved lost, both by irreversible moves
    pos = {}
    for l in open(rows):
        x = l.rstrip("\n").split("\t")
        if len(x) == len(head) and x[0] != "id":
            d = dict(zip(head, x))
            if d["undoable"] == "0" and (d["verdict"] == "WON" or d["verdict"] == "LOST" and (d["id"], d["at"], d["move"]) in ok):
                pos.setdefault((d["id"], d["at"]), {"WON": [], "LOST": []})[d["verdict"]].append(d["move"])
    both = {k: v for k, v in pos.items() if v["WON"] and v["LOST"]}
    text = "id,at,winning_moves,losing_moves\n" + "".join(f"{i},{k},{' '.join(v['WON'])},{' '.join(v['LOST'])}\n" for (i, k), v in both.items())
    (out / f"pairs_{name}.csv.gz").write_bytes(gzip.compress(text.encode(), 9, mtime=0))
    print(f"{name}: {len(both)} positions with both kinds of irreversible successor")
    print(f"{name}: {n} decisive mistakes in {len(deals)} of {len(done)} lines; {left} left out for want of a second proof")
