#!/bin/sh
# audit.sh CHECKPOINT : exit 0 complete and consistent, 3 consistent but incomplete, 1 failed. A result counts only with exit 0.
exec python3 "$(dirname "$0")/src/audit_bm.py" "$1"
