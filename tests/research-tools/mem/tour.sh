#!/bin/bash
# tour.sh TAG PART OF [VAR=VALUE ...]: part PART of OF of all levels, one after the other in the same game, on the guard-page heap (swarm/mem/h1.dll or DLL=). Books its own place. Result: logs/mem_tourTAG-PART.txt
cd "$(dirname "$(readlink -f "$0")")/../.."; t=$1 p=$2 of=$3; shift 3
python3 fps/slot.py --as=mem --dll=${DLL:-swarm/mem/h1.dll} --max=${MAX:-150} env TAG=m$t PARTS=$p OF=$of SECS=${SECS:-110} MS=${MS:-3000} MAD2HEAP=${HEAP:-3:0} "$@" python3 fps/tour.py ${CAP:-240} > logs/mem_tour$t-$p.txt 2>&1
cat logs/mem_tour$t-$p.txt | cut -c1-600; f=logs/tour${CAP:-240}m$t-$p.bin.heap; [ -e $f ] && { grep -c '^==' $f; tail -1 $f; }
