#!/bin/bash
# Builds data/packages/spider-spark.tar.gz: sources only, compiled on the target machine (x86-64 or ARM64). packages/spark/make.sh [ORDER-FILE]
set -e
cd "$(dirname "$0")/../.."
o=data/packages/spider-spark; rm -rf $o; mkdir -p $o
cp -r core $o/; cp tools/firstevent.cpp certify/winless.c packages/spark/{run,start,stop,status}.sh packages/spark/README.md $o/
all() { cat reports/open72/open72.txt reports/replication-open/open153.txt; }
python3 - "${1:-packages/spark/order.txt}" $o <<'P'
import sys
deck = dict(l.split() for f in ("reports/open72/open72.txt", "reports/replication-open/open153.txt") for l in open(f))
now = [l.split()[0] for f in ("reports/open72/open_now.txt", "reports/replication-open/open_now.txt") for l in open(f)]
order = [l.split()[0] for l in open(sys.argv[1])] if sys.argv[1] else []
now = [i for i in order if i in now] + [i for i in now if i not in order]
for name, ids in (("deals", now), ("controls_lost", ["251408", "209658"]), ("controls_won", ["301926", "793619"])):
    open(f"{sys.argv[2]}/{name}.txt", "w").writelines(f"{i} {deck[i]}\n" for i in ids)
P
chmod +x $o/*.sh
(cd $o && find . -type f ! -name SHA256SUMS | sort | xargs sha256sum > SHA256SUMS)
tar -C data/packages --owner=0 --group=0 --numeric-owner -czf data/packages/spider-spark.tar.gz spider-spark
sha256sum data/packages/spider-spark.tar.gz
