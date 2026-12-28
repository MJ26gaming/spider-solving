#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p bin
cxx=${CXX:-g++}
compile() {
    "$cxx" -O2 -std=c++20 -pthread -I../core/include "$@" -lz -lzstd
}
compile interface/reference_check.cpp ../core/src/reference.cpp ../core/src/card.cpp -o bin/reference_check
bin/reference_check "$(cat deck.txt)"
compile src/spiderbm2.cpp -DBENCH_RANK=102495 -o bin/plain-prefix
compile src/spiderbm2.cpp -DBENCH_RANK=102495 -DINDEXED_SUPPORT=1 -o bin/support-prefix
python3 interface/prefix_test.py
