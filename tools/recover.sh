#!/bin/bash
# recover.sh LIST OUT WIDTH K PROCS: repeats earlier archive searches (2 threads, 12,000,000 positions, seed 1) with the lines kept.
# LIST lines: "id deck positions beams". The original runs stopped on the clock; a repeat goes on until it has the recorded number of positions and beams, so machine load does not matter (safety limit 15 min).
cd "$(dirname "$0")/.." || exit 1
export A="900 $3 2 $4 12000000 target" O=$2; : > "$2"
xargs -a "$1" -P "$5" -L1 sh -c 'r=$(echo "$0 $1 $2 $3" | nice -n 5 build-rec/archivew $A); printf "%s\n" "$r" >> "$O"'
