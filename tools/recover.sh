#!/bin/bash
# recover.sh DEALS OUT SECONDS WIDTH K PROCS: the original archive settings (2 threads per deal, 12,000,000 positions, seed 1) with the lines kept
cd "$(dirname "$0")/.." || exit 1
export A="$3 $4 2 $5 12000000" O=$2; : > "$2"
xargs -a "$1" -P "$6" -L1 sh -c 'r=$(echo "$0 $1" | nice -n 5 build-rec/archivew $A); printf "%s\n" "$r" >> "$O"'
