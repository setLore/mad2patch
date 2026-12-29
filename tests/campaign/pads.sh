#!/bin/bash
# pads.sh: (inside slot.py) empty places for pads that take 1 ms each to ask (as Windows may): as shipped, with the fix, and with fast ones for comparison
cd "$(dirname "$(readlink -f "$0")")/.."
for x in "slow_old 1000 0" "slow_new 1000 1" "fast_new 0 1"; do set -- $x
  env LEVEL=Waterhole HUD=0 MAD2CAP=240 MAD2SLOWPAD=$2 MAD2PADS=$3 DXVK="d3d9.maxFrameRate = 0" timeout 34 python3 fps/run_test.py pads_$1 0 24 1 "0:0:0:32767;1500:4096:0:32767;1600:0:20000:20000;4000:loop" > /dev/null 2>&1; rm -rf test-lv/pads_$1; python3 fps/even.py pads_$1; done
