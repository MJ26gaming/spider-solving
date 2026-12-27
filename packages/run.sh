#!/bin/bash
# See README.md. usage: run.sh selftest|unpruned|search|proofs|collect
cd "$(dirname "$0")" || exit 1
export PROCS=${PROCS:-6} MEM_GB=${MEM_GB:-20} PYTHONPATH=python
mkdir -p results
each=$((MEM_GB * 1048576 / PROCS))   # KiB each process may use; above it a unit fails cleanly and is reported as KILLED
unpruned() {  # DEAL PARTS PROCS: complete play without a pruning rule, checked by losscheck -u
    local id=$1 parts=$2 out=results/unpruned-$1.txt cert=results/$1.full.cert
    [ -s "$cert" ] || { python3 -m spiderlab.fullcert "$(grep "^$id " work/natural_lost.txt | cut -d' ' -f2)" > "$cert.tmp" && mv "$cert.tmp" "$cert"; } || exit 1
    touch "$out"; export cert parts out each
    seq 0 $((parts - 1)) | grep -vxFf <(grep ACCEPTED "$out" | cut -d' ' -f1) | xargs -P "$3" -I{} bash -c 'ulimit -v $each; r=$(nice bin/losscheck -u -p {}/$parts $cert 2>/dev/null | grep -E "ACCEPTED|REJECTED"); echo "{} ${r:-KILLED}" >> $out'
    echo "$id: $(grep ACCEPTED "$out" | cut -d' ' -f1 | sort -un | wc -l) of $parts parts accepted"
}
case $1 in
selftest)
    sha256sum -c --quiet SHA256SUMS && echo "files intact" || exit 1
    awk '{print $1}' work/natural_lost.txt | xargs python3 -m spiderlab.xostream | diff -q - work/natural_lost.txt && echo "deals regenerated" || exit 1
    printf 'spiderloss 1\nclaim no-win\n' > results/bad.cert; bin/losscheck results/bad.cert | grep -q REJECTED && echo "damaged certificate rejected"; rm results/bad.cert
    head -1 work/open_deals.txt | bin/archive4 5 50 1 2 200000 r 1 1 1000 | cut -c1-100 ;;
unpruned)
    # largest groups need several GB each: few processes, then single parts again with all the memory
    p=$((PROCS < 3 ? PROCS : 3)); each=$((MEM_GB * 1048576 / p)); unpruned 5740341719 3700 $p
    each=$((MEM_GB * 1048576)); unpruned 5740341719 3700 1 ;;
search)
    export SECONDS_EACH=${SECONDS_EACH:-300} SEED=${SEED:-1001}; out=results/search-seed$SEED.txt; touch "$out"; export out each
    grep -vFf <(grep -oE '^[0-9]+ (WON|open)' "$out" | cut -d' ' -f1 | sed 's/$/ /') work/open_deals.txt | xargs -P "$PROCS" -L1 bash -c 'ulimit -v $each; r=$(echo "$0 $1" | nice bin/archive4 $SECONDS_EACH 200 1 3 3000000 r 1 $SEED 3000); [ -n "$r" ] && printf "%s\n" "$r" >> $out'
    awk 'NR==FNR{d[$1]=$2;next} $1=="LINE"{i=$2; $1=$2=""; sub(/^ +/,""); print d[i] "\t" $0}' work/open_deals.txt "$out" > results/wins-seed$SEED.tsv
    echo "$(grep -c ' WON' "$out") wins"; python3 wincheck.py results/wins-seed$SEED.tsv ;;
proofs)
    while read -r id deck; do [ -s results/proof-$id.txt ] && grep -q '^LOST' results/proof-$id.txt || python3 -m spiderlab.checksupport "$deck" "$PROCS" > results/proof-$id.txt; echo "$id $(tail -1 results/proof-$id.txt)"; done < work/natural_lost.txt ;;
collect) tar --exclude='*.cert' -czf spider-results.tar.gz results && echo spider-results.tar.gz ;;
*) sed -n 2p "$0" ;;
esac
