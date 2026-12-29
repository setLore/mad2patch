#!/bin/bash
# monk.sh TAG CASE ...: (inside one place of slot.py) random play in real time on the guard heap, one case after the other; SECS=, HEAP=. Notes: logs/mkTAG_*.bin.heap
cd "$(dirname "$(readlink -f "$0")")/../.."; t=$1; shift
for c in "$@"; do env PREFIXES="${PREFIX#$PWD/test-prefix}" TAG=$t MORE="MAD2HEAP=${HEAP:-11:0} $MORE" SECS=${SECS:-90} python3 fps/monkey.py $c; done
