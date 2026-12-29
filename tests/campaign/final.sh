#!/bin/bash
# final.sh NUMBER STREAM: the last test round with dll/rNUMBER.dll (release) and dll/tNUMBER.dll (test build). Start streams a and b at the same time; each books ONE place per part. Results: logs/camp/
cd "$(dirname "$(readlink -f "$0")")/.."; M=campaign; R=$PWD/$M/dll/r$1.dll T=$PWD/$M/dll/t$1.dll; [ -e $R ] && [ -e $T ] || exit 1; export RDLL=$R
c() { python3 fps/slot.py --as=main --dll=$T --max=${MAX:-1500} $M/camp.sh $1; }
e() { python3 fps/slot.py --as=main --dll=$T --max=600 "$@"; }
sed -i "s|dll/r[0-9]*.dll|dll/r$1.dll|; s|dll/t[0-9]*.dll|dll/t$1.dll|" $M/last.sh $M/protons.sh
if [ $2 = a ]; then for i in 0 1 2 3 4 5 6 7 8 9 10 11; do c lock-$i-12; done; e $M/last.sh ru > logs/camp/last-ru.txt 2>&1; c exit-240; c exit-30; c boost-9; c boost-31; MAX=5700 c long-5400-11
else for v in int240 int30 full vsync ru pl cs; do e $M/rel.sh $v; done; e $M/last.sh menu > logs/camp/last-menu.txt 2>&1; for i in 0 1 2 3 4 5 6 7 8 9 10 11; do c lev-$i-12-240; c lev-$i-12-30; done; c tour-240; c tour-30; c exit-20; c race
LV=MartyRace WHAT=639 MAX=5700 c long-5400-12; fi; echo "stream $2 finished $(date +%H:%M)"
