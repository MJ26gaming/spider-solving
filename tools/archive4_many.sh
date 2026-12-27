#!/bin/bash
# archive_many.sh OUT DEALFILE PROCS SECONDS WIDTH K NODES SIG BIAS SEED SUPPORT : one single-threaded archive4 per deal, results appended to OUT; deals already in OUT are skipped
cd "$(dirname "$0")/.." || exit 1
out=$1; deals=$2; p=$3; shift 3; touch "$out"; export A="$1 $2 1 $3 $4 $5 $6 $7 $8" O="$out"
grep -oE '^[^ ]+ (WON|open)' "$out" | cut -d' ' -f1 | sort > "$out.done"; awk -v D="$out.done" 'BEGIN{while((getline x < D)>0) d[x]} !($1 in d)' "$deals" | xargs -P "$p" -L1 sh -c 'r=$(echo "$0 $1" | nice -n 15 build/archive4 $A); printf "%s\n" "$r" >> "$O"'
rm "$out.done"
