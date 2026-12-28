#!/bin/bash
# State of the run, from files only; changes nothing. ./status.sh   (watch it: watch -n 30 ./status.sh)
cd "$(dirname "$0")" || exit 1
if [ -e results/.lock ] && ! flock -n results/.lock true; then echo "RUNNING (process $(cat results/.pid 2>/dev/null))"; else echo "NOT RUNNING"; fi
[ -e results/controls.ok ] && echo "controls: passed $(cat results/controls.ok)" || echo "controls: not finished"
if [ -e results/.now ]; then read -r id level t limit log < results/.now; now=$(date +%s); echo "now: deal $id, level $level, $(((now - t) / 60)) of at most $((limit / 60)) minutes"; echo "     $(tail -n 1 "$log" 2>/dev/null | cut -c1-160)"; fi
m=$(ps -C firstevent -o rss= 2>/dev/null | awk '{s+=$1} END {printf "%.1f", s/1048576}'); echo "memory of the listing: ${m:-0} GiB"
n=$(grep -c . deals.txt); for l in 1 2 3; do d=$(ls results/open/*.L$l.txt.done 2>/dev/null | wc -l); [ "$d" = 0 ] || echo "level $l: $d of $n deals ended: $(cat results/open/*.L$l.txt.done | cut -d' ' -f1 | sort | uniq -c | tr -s ' \n' ' ')"; done
[ -e results/VERIFICATION.txt ] && { echo "verification:"; sed 's/^/  /' results/VERIFICATION.txt; }
for f in results/COMPLETE.L*; do [ -e "$f" ] && head -1 "$f"; done
echo "last lines of logs/progress.log:"; tail -n 5 logs/progress.log 2>/dev/null | cut -c1-200 | sed 's/^/  /'
