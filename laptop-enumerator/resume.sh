#!/bin/sh
# resume.sh CHECKPOINT [seconds] [threads] : continue until done, the time is up, or a signal. Exit 0 complete, 20 paused.
cd "$(dirname "$0")"
[ -f "$1/ledger" ] || { echo "usage: resume.sh CHECKPOINT [seconds] [threads]"; exit 2; }
exec bin/spiderbm2 run "$(cat deck.txt)" "$1" "${3:-$(nproc)}" "${2:-86400}"
