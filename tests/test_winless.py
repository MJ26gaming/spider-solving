"""certify/winless.c: accepts small known losses and calls no position on hard winning lines lost."""
import pathlib
import subprocess
import sys
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
exe = pathlib.Path(tempfile.mkdtemp()) / "winless"
subprocess.run(["cc", "-O2", "-std=c99", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-o", exe, root / "certify/winless.c"], check=True)
deck = dict(l.split() for l in open(root / "reports/replication-open/open153.txt"))
wins = [l.replace("\t", " ") for l in open(root / "reports/replication-open/wins.txt")]
run = lambda *a, **k: subprocess.run([exe, "-m", "1", *a], capture_output=True, text=True, **k)
bad = 0
for i in ("188191", "988922"):
    r = run(deck[i], "-b", "2000")
    bad += r.returncode != 0 or not r.stdout.startswith("ACCEPTED")
r = run("-r", "-b", "150", input="".join(wins[::12]))
bad += r.returncode != 0 or " 0 called lost" not in r.stdout
print("winless:", r.stdout.strip() or r.stderr[-300:], "|", bad, "problems")
sys.exit(bad != 0)
