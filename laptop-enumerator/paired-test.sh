#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cxx=${CXX:-g++}
"$cxx" -std=c++17 -O2 -pthread interface/classclose.cpp -lz -lzstd -o "$tmp/plain"
"$cxx" -std=c++20 -O2 -pthread -DWITH_SUPPORT -I../core/include interface/classclose.cpp -lz -lzstd -o "$tmp/paired"
python3 - "$tmp" <<'PY'
import gzip, subprocess, sys
from pathlib import Path
tmp = Path(sys.argv[1])
with gzip.open('testcases/small.entries.gz') as f:
    sample = f.readlines()[::137]
win = [b'|KCQCJCTC9C8C7C6C5C4C3C2C/|AC/|/|/|/|/|/|/|/| - CDDHHSS\n']

def run(rows, mode='', budget=1, binary='paired'):
    out = tmp / 'exits'
    args = [tmp / binary, '--check', '--exits', out]
    if mode:
        args.extend(['--support', str(budget), '--mode', mode])
    log = subprocess.check_output(args, input=b''.join(rows)).decode()
    assert 'CHECK PASSED' in log
    counts = dict(line.rsplit(' ', 1) for line in log.splitlines()[2:])
    lines = out.read_bytes().splitlines()
    assert len(set(lines)) == len(lines) == int(counts['distinct exits'])
    return counts, set(lines)

base = run(sample, binary='plain')
assert base == run(sample)
for mode in ('entry', 'exit', 'both'):
    counts, exits = run(sample, mode)
    assert exits <= base[1] and exits == run(sample[::-1] + sample[:2], mode)[1]
    assert int(counts['over budget']) and int(counts['condemned'])
    if mode == 'exit':
        assert len(base[1]) == 1921 and len(exits) == 1601
        assert not run(sample, mode, 1500)[1]
    print(mode, counts['positions'], len(exits))
    assert run(win, mode, 1500)[1] == {b'|/|/|/|/|/|/|/|/|/| - CCDDHHSS'}
PY
