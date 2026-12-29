#!/bin/bash
# note.sh: (inside one place of slot.py) the game crashes on purpose, on the main thread and on another one: what does mad2patch_crash.txt say, and does the game end as without the DLL's note?
cd "$(dirname "$(readlink -f "$0")")/.."; f=$GAME/rtplugins/mad2patch_crash.txt; 
for c in 6000 -6000; do t=$(date +%s); env LEVEL=Waterhole HUD=0 MAD2CRASH=$c DXVK="d3d9.maxFrameRate = 0" timeout 34 python3 fps/run_test.py note_$c 0 22 1 "0:0:0:0" 2>&1 | grep -v "^$" | tail -4 | cut -c1-200; echo "-- $c: $(( $(date +%s) - t )) s"; cat test-lv/note_$c/rtplugins/mad2patch_crash.txt | cut -c1-300; rm -r test-lv/note_$c; done

