#!/bin/bash
# playall.sh NAME OF DLL [PARTS ...]: play.py over all levels in OF slices, one after the other, each slice with its own booking of ONE place (the other stays free). HEAP=, STEPS=, SECS=, SEED=, WHAT=, MODE= as in play.py. Result: logs/hp_NAME.txt
cd "$(dirname "$(readlink -f "$0")")/../.."; n=$1 of=$2 dll=$3; shift 3; P=("$@"); [ ${#P[@]} = 0 ] && P=($(seq 0 $((of - 1))))
for p in "${P[@]}"; do python3 fps/slot.py --as=mem --dll=$dll --max=${MAX:-420} python3 swarm/mem/play.py $n $p $of ${SEED:-5} ${WHAT:-79} >> logs/hp_$n.txt 2>&1; done
sort logs/hp_$n.txt | awk '{print}' | cut -c1-260; echo; python3 swarm/mem/names.py logs/hp_${n}_*.bin.heap | tail -${TAIL:-60}
