#!/bin/bash
# Builds data/packages/spider-work.tar.gz, described in packages/README.md
set -e
cd "$(dirname "$0")/.."
cmake -S . -B build-port -G Ninja -DSPIDER_ARCH=x86-64-v3 -DSPIDER_STATIC=ON > /dev/null
ninja -C build-port archive4 brute losscheck lastrow miles > /dev/null
o=data/packages/spider-work; mkdir -p $o/bin $o/work $o/python/spiderlab $o/results
cp build-port/{archive4,brute,losscheck,lastrow,miles} $o/bin/
cp certify/{wincheck.py,losscheck.c} $o/
cp python/spiderlab/{__init__,checkloss,checksupport,fullcert,xostream}.py $o/python/spiderlab/ 2>/dev/null || cp python/spiderlab/{checkloss,checksupport,fullcert,xostream}.py $o/python/spiderlab/
cp packages/{README.md,run.sh} $o/
cp $(ls -t reports/open72/open_?.txt | head -1) $o/work/open_deals.txt
cp reports/natural/deals.txt $o/work/natural_lost.txt
(cd $o && sha256sum bin/* work/* > SHA256SUMS)
tar -C data/packages --owner=0 --group=0 --numeric-owner -czf data/packages/spider-work.tar.gz spider-work
sha256sum data/packages/spider-work.tar.gz
