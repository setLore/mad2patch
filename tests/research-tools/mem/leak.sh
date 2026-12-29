#!/bin/bash
# leak.sh NAME DLL "LEVELS": those levels one after the other, then all of them again, in one game; memory every 3 s -> logs/leak_NAME.txt
cd "$(dirname "$(readlink -f "$0")")/../.."; n=$1 d=$2 l=$3
python3 fps/slot.py --as=mem --dll=$d --max=260 env TAG=leak$n PARTS=0 OF=1 SECS=${SECS:-200} MS=${MS:-2500} ONLY="$l $l $l" EXTRA="python3 $PWD/swarm/mem/vma.py 3 90 $PWD/logs/leak_$n.txt" python3 fps/tour.py 240 2>&1 | cut -c1-300; cat logs/leak_$n.txt
