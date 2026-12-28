#!/bin/sh
# A few minutes at most. Every line must say ok; the script stops at the first failure.
cd "$(dirname "$0")"; set -e
bin/test_pagestore
T=$(mktemp -d); DECK=$(cat deck.txt); export SAMPLE5=20000
totals() { awk '/^B /{s=$2;m=$3;d=$4;e=$6} /^K /{s+=$6;m+=$7;d+=$8;e+=$9} END{print s,m,d,e}' "$1/ledger"; }
expect="234517 625367 234283 0"
check() { got=$(totals "$2"); python3 src/audit_bm.py "$2" > "$T/audit" || { cat "$T/audit"; echo "FAILED audit: $1"; exit 1; }; [ "$got" = "$expect" ] || { echo "FAILED $1: $got, expected $expect"; exit 1; }; echo "$1: ok"; }
bin/spiderbm2.test init "$DECK" "$T/a" >/dev/null; bin/spiderbm2.test run "$DECK" "$T/a" 4 900 >/dev/null; check "validation case" "$T/a"
for p in mid-segment mid-ledger after-segments after-commit after-delete; do
  rm -rf "$T/c"; bin/spiderbm2.test init "$DECK" "$T/c" >/dev/null
  rc=0; CRASH_AT=$p bin/spiderbm2.test run "$DECK" "$T/c" 4 900 >/dev/null 2>&1 || rc=$?
  [ "$rc" -eq 137 ] || { echo "Expected SIGKILL at $p, got $rc"; exit 1; }
  bin/spiderbm2.test run "$DECK" "$T/c" 4 900 >/dev/null; check "forced crash $p, resumed" "$T/c"
done
gzip -dc testcases/small.entries.gz > "$T/entries"
bin/classclose --check < "$T/entries" > "$T/closure"
grep -q '^CHECK PASSED:' "$T/closure"
sed '1d' "$T/closure" > "$T/actual"
sed '/^classkey /d' testcases/small.expected.txt > "$T/expected"
diff -u "$T/expected" "$T/actual"
echo "fixture and plain hash closure: ok"
python3 -E analysis/scc/reduced.py 5 1
rm -rf "$T"
echo "SELFTEST PASSED"
