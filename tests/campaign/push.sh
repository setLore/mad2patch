#!/bin/bash
# push.sh: known loading crash (igCore 0x40923) forced: the loading thread waits 2 ms between the two writes; first without, then with work()
cd "$(dirname "$(readlink -f "$0")")/.."; export OF=1 PARTS=0 HUD=0
for w in 0 1; do echo "== MAD2WORK=$w"; TAG=mainP$w ONLY="Waterhole BraveNewWild MartyRace" SECS=42 MS=1500 MAD2PUSH=2000:0 MAD2WORK=$w python3 fps/tour.py 240 | cut -c1-400; tail -n 1 logs/tour240mainP$w-0.bin.push; done
