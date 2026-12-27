#!/bin/bash
# tools/build.sh NAME...: build single tools without touching the CMake targets already in use. ARCH=x86-64-v3 for another machine (default: this one)
cd "$(dirname "$0")/.." || exit 1
for t in "$@"; do { g++ -std=c++23 -O3 -march=${ARCH:-native} -Wall -Wextra -Wno-stringop-overflow -Icore/include tools/$t.cpp build/libspidercore.a build/libspiderverify.a -o build/$t 2>&1 | grep -E "error|warning" ; } & done; wait
