#!/bin/bash
# Stops a run started here. Finished deals stay finished; ./start.sh goes on.
cd "$(dirname "$0")" || exit 1
p=$(cat results/.pid 2>/dev/null) || { echo "not running"; exit 0; }
kill -0 "$p" 2>/dev/null || { echo "not running"; rm -f results/.pid; exit 0; }
tree() { local c; echo "$1"; for c in $(pgrep -P "$1"); do tree "$c"; done; }
all=$(tree "$p")   # collected before anything is stopped, so that no child is left behind
kill -TERM $all 2>/dev/null
for _ in $(seq 20); do sleep 0.5; alive=; for c in $all; do kill -0 "$c" 2>/dev/null && alive="$alive $c"; done; [ -z "$alive" ] && break; done
[ -n "$alive" ] && kill -KILL $alive 2>/dev/null
rm -f results/.pid results/.now; echo "stopped"
