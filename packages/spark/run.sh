#!/bin/bash
# Complete listings of open deals on one large-memory machine. Usually started by ./start.sh. Usage: ./run.sh [LEVEL]   (1: 30 min per deal, 2: 4 h, 3: 24 h)
# Stop with Ctrl-C at any time and start again: finished deals are skipped, the interrupted one starts over (from the last row, if it had got that far).
# Settings: THREADS (default all cores), MEM_GIB (default 64, enforced as a limit on address space: a run that needs more ends as UNKNOWN), DEALS (default deals.txt).
set -u
cd "$(dirname "$0")" || exit 1
LEVEL=${1:-1}; THREADS=${THREADS:-$(nproc)}; MEM_GIB=${MEM_GIB:-64}; DEALS=${DEALS:-deals.txt}; CXX=${CXX:-g++}; CC=${CC:-gcc}
case $LEVEL in 1) LIMIT=1800; BUDGET=20000; FROM=3;; 2) LIMIT=14400; BUDGET=200000; FROM=3;; 3) LIMIT=86400; BUDGET=200000; FROM=2;; *) echo "level 1, 2 or 3"; exit 2;; esac
mkdir -p bin results logs
exec 9> results/.lock; flock -n 9 || { echo "already running here (see ./status.sh)"; exit 1; }
say() { echo "$(date '+%F %T') $*" | tee -a logs/progress.log; }
rm -f results/COMPLETE.L$LEVEL; echo $$ > results/.pid
trap 'say "stopped by a signal; start again with the same command to go on"; rm -f results/.pid results/.now; exit 130' INT TERM
if [ ! -x bin/firstevent ] || [ ! -x bin/winless ]; then
  case $(uname -m) in aarch64) ARCH=-mcpu=native;; *) ARCH=-march=native;; esac
  # an older compiler may not know the processor: then build without tuning
  echo 'int main(void) { return 0; }' > bin/try.c; $CC $ARCH -o bin/try bin/try.c 2>/dev/null && bin/try || ARCH=
  say "building with $($CXX --version | head -1) ${ARCH:-(no tuning)}"
  $CXX -std=c++20 -O3 $ARCH -pthread -Icore/include -o bin/firstevent.new firstevent.cpp core/src/*.cpp && mv bin/firstevent.new bin/firstevent || { say "build failed"; exit 1; }
  $CC -std=c99 -O3 $ARCH -w -o bin/winless.new winless.c && mv bin/winless.new bin/winless || { say "build failed"; exit 1; }
fi
# memory plan: a quarter for shared verdicts, half for positions (about 230 bytes each), the rest spare
MEMO=$((MEM_GIB * 5 / 4)); POS=$((MEM_GIB * 1000000 * 2))
list() { # FILE-OF-DEALS OUT-FOLDER: every deal not yet finished at this level
  mkdir -p "$2"
  while read -r id deck; do
    out=$2/$id.L$LEVEL.txt; [ -e "$out.done" ] && continue
    grep -qs "^$id LOST" "$2/$id".L*.txt && continue
    mkdir -p "$2/starts.L$LEVEL"; start=-; s=$2/starts.L$LEVEL/${id}_5.cert
    # go on from the last stock row only with a complete list of starts: same deck, as many lines as its header says, and the log of the stages before it
    if [ -s "$s" ] && [ -s "$out" ] && grep -q "stage 4: starts" "$out" "$out.before" 2>/dev/null && [ "$(sed -n 1p "$s")" = "deck $deck" ] && [ "$(sed -n 2p "$s")" = "stage 5 $(($(wc -l < "$s") - 2))" ]; then
      start=$s; grep -q "stage 4: starts" "$out" && cp "$out" "$out.before"; say "$id: going on from the last stock row"
    else rm -f "$s" "$out.before"; fi
    t=$(date +%s); say "start $id level $LEVEL"; echo "$id $LEVEL $t $LIMIT $out.log" > results/.now
    # First with tests from the fourth row on, for a third of the time; then from the row FROM on. Which is faster depends on the deal; both are sound.
    for F in 4 $FROM; do
      if [ $F = 4 ]; then sec=$((LIMIT / 3)); else sec=$((LIMIT - LIMIT / 3)); [ -s "$out" ] && cp "$out" "$out.first"; fi
      echo "$id $deck" | (ulimit -v $((MEM_GIB * 1048576)); exec timeout $sec bin/firstevent $THREADS 1 3000000 $POS 0 "$2/starts.L$LEVEL" $BUDGET 1 1 $MEMO $F $start $POS) > "$out" 2> "$out.log"; rc=$?
      [ $rc -ge 129 ] && [ $rc -ne 134 ] && [ $rc -ne 137 ] && [ $rc -ne 139 ] && exit $rc
      v=$(grep -E "^$id " "$out" | cut -d' ' -f2); case "$v" in LOST*|WIN) break;; *) v="UNKNOWN(${v:-code $rc})";; esac
      [ "$F" = "$FROM" ] && break
    done
    r="$id $v level $LEVEL $(($(date +%s) - t)) s | $(tail -n 1 "$out.log" | cut -c1-150)"; echo "$r" >> "$2/summary.txt"; say "end $r"; echo "$v $(date '+%F %T')" > "$out.done"; rm -f results/.now
  done < "$1"
}
# controls: two deals proved lost must come out LOST, two winnable ones must not
if [ ! -e results/controls.ok ]; then
  L=$LEVEL; LEVEL=1; LIMIT0=$LIMIT; LIMIT=900; B=$BUDGET; F0=$FROM; BUDGET=20000; FROM=3; list controls_lost.txt results/controls; LIMIT=60; list controls_won.txt results/controls; LEVEL=$L; LIMIT=$LIMIT0; BUDGET=$B; FROM=$F0
  while read -r id _; do grep -qs "^$id LOST" results/controls/$id.L1.txt || { say "CONTROL FAILED: $id should be LOST"; exit 1; }; done < controls_lost.txt
  while read -r id _; do grep -qs "^$id LOST" results/controls/$id.L1.txt && { say "CONTROL FAILED: $id can be won"; exit 1; }; done < controls_won.txt
  date '+%F %T' > results/controls.ok; say "controls passed"
fi
list "$DEALS" results/open
# second proof, other program: every deal found lost, in 64 parts; finished parts are kept
for f in results/open/*.L?.txt; do
  [ -e "$f" ] || continue; id=$(basename "$f" | cut -d. -f1); grep -q "^$id LOST" "$f" || continue; mkdir -p results/second/$id; deck=$(grep "^$id " "$DEALS" | cut -d' ' -f2)
  export id deck; say "second proof $id"; seq 0 63 | xargs -P "$THREADS" -I{} sh -c 'o=results/second/$id/{}.txt; grep -qs ACCEPTED $o || bin/winless $deck -f 4 -b 200000 -p {}/64 -m 2 > $o'
  n=$(cat results/second/$id/*.txt | grep -c "ACCEPTED (this part only)"); [ "$n" = 64 ] && v=VERIFIED || v="NOT VERIFIED"
  grep -v "^$id " results/VERIFICATION.txt > results/.v 2>/dev/null; echo "$id LOST by $(basename "$f"), second proof $n of 64 parts: $v ($(date '+%F %T'))" >> results/.v; mv results/.v results/VERIFICATION.txt; say "$(grep "^$id " results/VERIFICATION.txt)"
done
n=$(grep -c . "$DEALS"); d=$(while read -r id _; do ls results/open/$id.L$LEVEL.txt.done 2>/dev/null || { grep -ls "^$id LOST" results/open/$id.L*.txt | head -1; }; done < "$DEALS" | grep -c .)
{ echo "level $LEVEL complete $(date '+%F %T'): $d of $n deals handled"; echo "controls passed $(cat results/controls.ok)"; echo "limits: $LIMIT s, $MEM_GIB GiB, $THREADS threads"; echo "machine: $(uname -m), $(nproc) cores, $($CXX --version | head -1)"; echo "programs: $(sha256sum bin/firstevent bin/winless | tr '\n' ' ')"
  echo "verdicts at this level:"; cat results/open/*.L$LEVEL.txt.done 2>/dev/null | cut -d' ' -f1 | sort | uniq -c; echo "verification:"; cat results/VERIFICATION.txt 2>/dev/null || echo "no deal found lost"; } > results/COMPLETE.L$LEVEL
rm -f results/.pid results/.now; (cd results && find . -type f ! -name SHA256SUMS ! -path '*/starts.*' ! -name '.*' | sort | xargs sha256sum > SHA256SUMS)
tar czf results.tar.gz --exclude='starts.*' --exclude='.lock' results logs; say "level $LEVEL complete; send back $(pwd)/results.tar.gz"
