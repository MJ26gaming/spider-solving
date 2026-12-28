#!/bin/sh
# Run after sh laptop-enumerator/hybrid-test.sh from a full checkout.
set -eu
cd "$(dirname "$0")/.."
root=$PWD
test -x laptop-enumerator/bin/support-prefix
tmp=$(mktemp -d "$root/laptop-enumerator/bin/check.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
ln -s "$root/laptop-enumerator" laptop-enumerator
src="$root/hybrid-validation"
compile() {
    "${CXX:-g++}" -O2 -std=c++20 -pthread -I"$root/core/include" -Ilaptop-enumerator/src "$@" \
        "$root/core/src/reference.cpp" "$root/core/src/card.cpp" -lz -lzstd
}
compile "$src/reduced.cpp" -o reduced
./reduced
compile -DINDEXED_SUPPORT=64 "$src/endings.cpp" -o endings-cache
python3 "$src/compression.py"
python3 "$src/stress.py"
compile -DINDEXED_SUPPORT=64 "$src/winning_replay.cpp" "$root/core/src/deal.cpp" -o replay
cat "$root"/reports/no-return/lines_ordinary.txt "$root"/reports/no-return/lines_hard.txt | ./replay
