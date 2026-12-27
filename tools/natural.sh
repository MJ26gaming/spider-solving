#!/bin/bash
# natural.sh START COUNT THREADS OUT: random deals (xoshiro stream) that need all five stock rows before any event is possible, by chunks of 50 million; resumable
cd "$(dirname "$0")/.." || exit 1
mkdir -p "$4"
for ((i = $1; i < $1 + $2; i += 50000000)); do [ -f "$4/$i.txt" ] || { build/late xo $i 50000000 "$3" 5 > "$4/$i.tmp" 2> "$4/$i.log" && mv "$4/$i.tmp" "$4/$i.txt"; } || exit 1; done
