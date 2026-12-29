#!/bin/sh
# aspect.sh ROUNDS [NAME=VALUE ...]: starts the game normally (real time), 4 side by side, and prints the shape the game's menus were laid out for (script variable "Aspect Ratio"; 1.78 is right on the 1280x720 test screen)
cd "$(dirname "$0")/.."; n=$1; shift; export "$@" HUD=0 DXVK="d3d9.maxFrameRate = 0" LEVEL="${LEVEL:-title}" MAD2DUMP=${DUMP:-9000} GAME="${GAME:-$PWD/test-mk}"
one() { for i in $(seq $n); do PREFIX=$PWD/test-prefix$1 python3 fps/run_test.py asp$1_$i 0 ${SECS:-14} 1 "0:0:0:0" >/dev/null 2>&1; echo "$1 $i: $(grep -a "Aspect Ratio" logs/asp$1_$i.bin.vars | head -2 | tr '\n' ' ')"; rm -f logs/asp$1_$i.*; rm -rf test-lv/asp$1_$i; done; }
one "" & one -c & one -d & one -e & wait
