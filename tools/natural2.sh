#!/bin/bash
# natural2.sh IN OUT LIMIT PROCS: support rule on "id deck" lines, one process per block of 40 deals, results appended (id verdict states seconds)
cd "$(dirname "$0")/.." || exit 1
export LIM=$3 OUT=$2; : > "$2"; d=$(mktemp -d); split -l ${5:-40} "$1" "$d/b."
ls "$d"/b.* | xargs -P "$4" -I{} sh -c 'build/support_try $LIM < {} > {}.o; cat {}.o >> "$OUT"'; rm -r "$d"
