"""Hostile tests for certify/losscheck.c. Compiles it itself; needs only cc and Python."""
import pathlib
import random
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "python"))
from spiderlab.verify import generate  # noqa: E402

LOSS = ROOT / "certify/losses"
work = pathlib.Path(tempfile.mkdtemp())
exe = work / "losscheck"
subprocess.run(["cc", "-O2", "-std=c99", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-o", exe, ROOT / "certify/losscheck.c"], check=True)
g = random.Random(5)
jobs = []


def case(name, lines, want, *opt):
    f = work / f"{len(jobs)}.cert"
    f.write_text("\n".join(lines) + "\n")
    jobs.append((name, f, want, opt))


def run(j):
    name, f, want, opt = j
    r = subprocess.run([exe, *opt, f], capture_output=True, text=True, timeout=300)
    ok = (r.returncode == 0) == want and r.returncode in (0, 1) and "Sanitizer" not in r.stderr
    return name, ok, r.stdout.strip() + r.stderr[:300]


small = {i: (LOSS / f"{i}.cert").read_text().splitlines() for i in (28522, 459237, 493329, 633128, 813942)}
small |= {i: (ROOT / f"certify/losses-replication/{i}.cert").read_text().splitlines() for i in (188191, 988922)}
for i, c in small.items():
    case(f"{i} intact", c, True)
c = small[813942]
heads = [k for k, l in enumerate(c) if l.startswith("stage")] + [len(c) - 1]
for s in range(1, len(heads) - 1):  # leave out one position the proof needs
    for _ in range(4):
        k = g.randrange(heads[s] + 1, heads[s + 1])
        d = c[:k] + c[k + 1:]
        _, stage, n = d[heads[s]].split()
        d[heads[s]] = f"stage {stage} {int(n) - 1}"
        case(f"stage {stage}: one successor missing", d, False)
        d = c[:]
        a, b = g.sample(range(10), 2)  # damage one position: exchange the top cards of two columns that differ
        col = d[k].split("/")
        if col[a][-2:] != col[b][-2:]:
            col[a], col[b] = col[a][:-2] + col[b][-2:], col[b][:-2] + col[a][-2:]
            d[k] = "/".join(col)
            case(f"stage {stage}: two cards exchanged", d, False)
        d = c[:]
        d[k] = d[k][:-3] + "X" + d[k][-2:]
        case("unreadable card", d, False)
case("cut short", c[:heads[2] + 5] , False)
case("last stage left out", c[:heads[-2]] + ["end"], False)
case("stages swapped", c[:heads[1]] + c[heads[2]:heads[3]] + c[heads[1]:heads[2]] + c[heads[3]:], False)
case("no positions at all", c[:3] + ["end"], False)
case("wrong count", [l.replace("stage 1 975", "stage 1 974") for l in c], False)
case("extra harmless copy", c[:heads[1] + 1] + [c[heads[1] + 1]] + c[heads[1] + 1:heads[2]] + c[heads[2]:], False)  # count no longer fits
case("wrong header", ["spiderloss 2"] + c[1:], False)
case("no claim", c[:1] + c[2:], False)
case("three of a card", c[:2] + ["deck " + c[2][5:7] + c[2][5:7] + c[2][5:7] + c[2][11:]] + c[3:], False)
case("deck of another loss", c[:2] + small[459237][2:3] + c[3:], False)
case("huge count", c[:3] + ["stage 0 99999999999"] + c[4:], False)
case("too many cards in a column", c[:4] + ["0|" + "AS" * 104 + "/0|" * 9] + c[5:], False)
for i in range(300):  # false claims about deals that can be won
    d = generate("dev", i)
    case(f"dev {i} claimed lost, nothing listed", ["spiderloss 1", "claim no-event", "deck " + d, "end"], False)
    if i < 20:
        cols = [d[2 * k:108:20] for k in range(10)]
        case(f"dev {i} claimed lost, start listed", ["spiderloss 1", "claim no-win", "deck " + d, "stage 0 1", "/".join(f"{len(x) // 2 - 1}|{x}" for x in cols), "end"], False)
for i in range(60):  # one swap in a stuck deal: accepted exactly when the separate Python rule agrees
    from spiderlab.verify import structural_loss
    x = [small[28522][2][5:][k:k + 2] for k in range(0, 208, 2)]
    a, b = g.sample(range(104), 2)
    x[a], x[b] = x[b], x[a]
    d = "".join(x)
    case(f"stuck deal with cards {a},{b} exchanged", ["spiderloss 1", "claim no-event", "deck " + d, "end"], structural_loss(d))
# second rule (-s)
c = (ROOT / "certify/losses-supply/300092.cert").read_text().splitlines()
heads = [k for k, l in enumerate(c) if l.startswith("stage")] + [len(c) - 1]
for part in range(12):  # stages 0 and 1 of the large proof
    case(f"300092 part {part}", c, True, "-s", "20000", "-p", f"{part}/288")
for s in (1, 2):
    k = heads[s] + 1  # the part that produces the first position of the stage must miss it
    d = c[:k] + c[k + 1:]
    d[heads[s]] = f"stage {s} {heads[s + 1] - heads[s] - 2}"
    case(f"300092 without one position of stage {s}", d, False, "-s", "20000")
case("300092 without the second rule", c, False)
case("300092 with too little work allowed", c, False, "-s", "3")
for i in range(40):  # false claims
    d = generate("dev", i)
    cols = [d[2 * k:108:20] for k in range(10)]
    for claim in ("no-win", "no-event"):
        case(f"dev {i} {claim} with -s", ["spiderloss 1", "claim " + claim, "deck " + d, "stage 0 1", "/".join(f"{len(x) // 2 - 1}|{x}" for x in cols), "end"], False, "-s", "2000")
with ThreadPoolExecutor(6) as ex:
    res = list(ex.map(run, jobs))
bad = [r for r in res if not r[1]]
for r in bad:
    print("FAIL", *r)
print(f"certificate tests: {len(res) - len(bad)} of {len(res)} passed ({sum(j[2] for j in jobs)} must be accepted, {sum(not j[2] for j in jobs)} rejected)")
sys.exit(bool(bad))
