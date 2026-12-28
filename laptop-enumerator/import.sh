#!/bin/sh
# import.sh SOURCE_CHECKPOINT NEW_DIR : copy a checkpoint of a STOPPED run and check every segment. The source is not changed.
set -e
cd "$(dirname "$0")"
[ -f "$1/ledger" ] && [ -n "$2" ] && [ ! -e "$2" ] || { echo "usage: import.sh SOURCE_CHECKPOINT NEW_DIR (NEW_DIR must not exist)"; exit 2; }
cp -r "$1" "$2"
rc=0; python3 src/audit_bm.py "$2" || rc=$?
[ $rc = 0 ] || [ $rc = 3 ] || { echo "IMPORT FAILED: audit exit $rc"; exit 1; }
echo "imported (audit exit $rc: 0 = complete, 3 = consistent but incomplete)"
