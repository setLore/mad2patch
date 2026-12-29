#!/bin/bash
# boosts.sh "SETTINGS A" "SETTINGS B" [NAME]: counts landing boosts in two runs side by side (GAME=folder in the settings possible)
cd "$(dirname "$(readlink -f "$0")")/.."; export HUD=0 DXVK="d3d9.maxFrameRate = 0" LEVEL=Waterhole MAD2SEED=${SEED:-9}; N=${3:-b}
(env PREFIX=$PWD/test-prefix $1 timeout 48 python3 fps/run_test.py ${N}A 0 ${T:-34} 1 land >/dev/null) & (env PREFIX=$PWD/test-prefix-c $2 timeout 48 python3 fps/run_test.py ${N}B 0 ${T:-34} 1 land >/dev/null) & wait; rm -rf test-lv
python3 -B fps/analyse.py ${N}A ${N}B 2>/dev/null | grep "ticks/s"; echo "$1"; python3 -B fps/landings.py ${N}A; echo "$2"; python3 -B fps/landings.py ${N}B
