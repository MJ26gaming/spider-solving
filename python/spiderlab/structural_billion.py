"""Verify and summarise the billion-deal structural screen. python -m spiderlab.structural_billion"""
import glob
import json
import pathlib
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

from .stats import lower_bound, upper_bound
from .verify import generate, structural_loss

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "reports/structural-billion"


def one(line):
    _, i, deck = line.split()
    cert = f"spiderloss 1\nclaim no-event\ndeck {deck}\nend\n"
    c = subprocess.run([ROOT / "build/losscheck", "/dev/stdin"], input=cert, text=True, capture_output=True)
    return int(i), deck, generate("structural-billion", int(i)) == deck, structural_loss(deck), c.returncode == 0


if __name__ == "__main__":
    man = json.loads((OUT / "manifest.json").read_text())
    n = man["count"]
    files = sorted(glob.glob(str(OUT / "chunks/*.txt")))
    logs = [open(f[:-4] + ".txt.log").read() for f in files]
    screened = sum(int(re.search(r" n=(\d+)", x).group(1)) for x in logs)
    counts = [int(re.search(r"structural=(\d+)", x).group(1)) for x in logs]
    lines = [l for f in files for l in open(f)]
    assert screened == n and len(lines) == sum(counts), (screened, len(lines))
    with ProcessPoolExecutor(6) as ex:
        res = sorted(ex.map(one, lines, chunksize=32))
    bad = [r for r in res if not all(r[2:])]
    assert len({r[0] for r in res}) == len(res)
    with open(OUT / "losses.csv", "w") as f:
        f.write("index,deck\n" + "".join(f"{i},{d}\n" for i, d, *_ in res))
    k = len(res)
    chi = sum((c - k / 40) ** 2 / (k / 40) for c in counts)
    r = {"deals": n, "losses": k, "failed_checks": len(bad), "rate_per_million": k / n * 1e6,
         "two_sided_95_per_million": [lower_bound(k, n, 0.975) * 1e6, upper_bound(k, n, 0.975) * 1e6],
         "two_sided_99_per_million": [lower_bound(k, n, 0.995) * 1e6, upper_bound(k, n, 0.995) * 1e6],
         "chunk_counts": counts, "chunk_chi_square_39df": chi, "screen_seconds": sum(float(re.search(r" s=([\d.]+)", x).group(1)) for x in logs)}
    (OUT / "summary.json").write_text(json.dumps(r, indent=1) + "\n")
    print(json.dumps(r, indent=1))
    sys.exit(bool(bad))
