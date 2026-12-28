#!/bin/sh
# Needs g++ (C++17), zlib and zstd development files (Ubuntu: apt install g++ zlib1g-dev libzstd-dev python3).
set -e
cd "$(dirname "$0")"; mkdir -p bin
CXX=${CXX:-g++}
F="-O2 -std=c++17 -pthread"
$CXX $F -o bin/spiderbm2 src/spiderbm2.cpp -lz -lzstd
$CXX $F -DTEST -o bin/spiderbm2.test src/spiderbm2.cpp -lz -lzstd
$CXX $F -o bin/test_pagestore src/test_pagestore.cpp -lzstd
$CXX --version | head -1 > bin/built-with.txt; uname -m >> bin/built-with.txt
for target in src/spiderbm interface/classclose interface/export interface/events analysis/scc/classscc; do
    "$CXX" $F -o "bin/${target##*/}" "$target.cpp" -lz -lzstd
done
echo built
