#!/bin/bash
# losscheck_all.sh CERT PARTS PROCS OUT [-u]: checks all parts of a certificate, resumable; ends with the number accepted. A part that is killed or rejected is not counted.
cd "$(dirname "$0")/.." || exit 1
touch "$4"; export U=$5 C=$1 N=$2 O=$4
seq 0 $(($2 - 1)) | grep -vxFf <(grep ACCEPTED "$4" | cut -d' ' -f1) | xargs -P "$3" -I{} sh -c 'r=$(build/losscheck $U -p {}/$N $C); echo "{} ${r:-KILLED}" >> $O; true'
echo "$(grep ACCEPTED "$4" | cut -d' ' -f1 | sort -un | wc -l) of $2 parts accepted; other lines: $(grep -vc ACCEPTED "$4")"
