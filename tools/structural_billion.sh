#!/bin/bash
# Billion-deal structural screen, stream "structural-billion" of the study's SHA-256 generator, indices 0..999999999. Resumable: finished chunks are kept.
# Fixed in advance: n = 1e9, no stopping rule. Usage: tools/structural_billion.sh THREADS
cd "$(dirname "$0")/.." || exit 1
out=reports/structural-billion/chunks; N=25000000
[ -f reports/structural-billion/manifest.json ] || printf '{"stream":"structural-billion","generator":"sha256ctr-fy-v1","start":0,"count":1000000000,"chunk":%d,"commit":"%s","scan2_sha256":"%s","started":"%s"}\n' \
  $N "$(git describe --always --dirty)" "$(sha256sum build/scan2 | cut -d' ' -f1)" "$(date -u +%FT%TZ)" > reports/structural-billion/manifest.json
for i in $(seq 0 39); do
  f=$out/$(printf %02d "$i").txt; [ -f "$f" ] && continue
  build/scan2 ds:structural-billion $((i * N)) $N "${1:-14}" 0 > "$f.tmp" 2> "$f.log" && mv "$f.tmp" "$f" || exit 1
done
