#!/bin/bash
# Six archive variants, same deals, same time. usage: compare72.sh PROCS SECONDS
cd "$(dirname "$0")/.." || exit 1
while read -r sig k bias; do
  tools/archive_many.sh reports/open72/runs/cmp_${sig}_b$bias.txt reports/open72/open72.txt "$1" "$2" 200 "$k" 1500000 "$sig" "$bias" 1
  echo "$sig $bias $(grep -c WON reports/open72/runs/cmp_${sig}_b$bias.txt)"
done <<< "r 3 1
s 3 1
h 3 1
c 3 1
x 1 1
r 3 6"
