#!/bin/bash
# Rebuild evidence. Only the coordinator sets SPIDER_PUBLISH_DOCS=1 for generated tables.
cd "$(dirname "$0")/.." || exit 1
PYTHONPATH=python python3 -m spiderlab.milestones reports/open72/open72.txt reports/open72 "reports/open72/milestones/*.txt" "reports/open72/runs/*.txt" "reports/open72/recovery/*.txt" --observed=reports/phase3/unresolved_deals.csv > /dev/null || exit 1
python3 tools/update_counts.py && python3 tools/update_replication.py && python3 tools/update_combined.py
