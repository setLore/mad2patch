#!/bin/bash
# shut.sh "MS ...": inside slot.py: the window closed while a later level loads; crash log, crash note, time until the process is gone
cd "$(dirname "$(readlink -f "$0")")/.."; export OF=1 PARTS=0 HUD=0
for ms in $1; do t=sh$ms; rm -f logs/tour240$t-0.bin* logs/close-*$t*.txt; TAG=$t SECS=38 ONLY="${L:-Waterhole MartyRace IslandFever}" EXTRA="python3 $PWD/campaign/shut.py tour240$t-0 1 $ms" python3 fps/tour.py 240 > logs/shut_$ms.out 2>&1
echo "$ms ms: $(cat logs/close-*$t*.txt 2>/dev/null | tr '\n' ' ' | cut -c1-110) | crash log: $(ls logs/tour240$t-0.bin.txt logs/tour240$t-0.bin.hang 2>/dev/null | tr '\n' ' ') $(tail -1 logs/shut_$ms.out | cut -c1-150)"; done
