#!/bin/bash
# Starts run.sh inside GNU Screen, detached: ./start.sh [LEVEL]. It goes on after logout. Look: ./status.sh. Attach: screen -r spider (leave with Ctrl-A D). Stop: ./stop.sh
cd "$(dirname "$0")" || exit 1
command -v screen > /dev/null || { echo "screen is not installed; use: nohup ./run.sh ${1:-1} >> logs/run.log 2>&1 &"; exit 1; }
mkdir -p logs results
if [ -e results/.lock ] && ! flock -n results/.lock true; then echo "already running"; ./status.sh; exit 1; fi
screen -dmS spider bash -c "./run.sh ${1:-1} 2>&1 | tee -a logs/run.log"
sleep 2; ./status.sh
