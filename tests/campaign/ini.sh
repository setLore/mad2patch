#!/bin/bash
# ini.sh CASE ...: (one place of slot.py) the release file ($R) in a fresh copy: is mad2patch.ini made, left alone, read? Results logs/ini.txt, pictures logs/ini_CASE.png
cd "$(dirname "$(readlink -f "$0")")/.."; [ -n "$MAD2SLOT" ] || exit 1; R=${R:-../src/mad2patch.dll}
go() { env HUD=0 DXVK="d3d9.maxFrameRate = 0" GAME="$g" SHOT="10" WINEDEBUG=+seh EXTRA="python3 $PWD/fps/closegame.py 12" timeout 40 python3 fps/run_test.py ini_$1 0 19 1 > logs/ini_$1.out 2>&1; echo "$1: $(ls -l --time-style=+%T $r | awk '/mad2patch/{print $5,$6,$7}' | tr '\n' ' ')| $(md5sum $r/mad2patch.ini 2>/dev/null | cut -c1-8) | faults $(grep -c 'Unhandled' logs/ini_$1.log) | $(tr '\n' ' ' < logs/close-ini_$1.txt | cut -c1-60)" | tee -a logs/ini.txt; }
for c in "$@"; do g=$PWD/test-ini-$c r=$g/rtplugins; rm -rf "$g"; cp -a --reflink=auto game-original "$g"; rm -f $r/mad2patch*; cp $R $r/mad2patch.dll
case $c in
none) go none; cp $r/mad2patch.ini logs/ini_made.ini; go none2; sed -i 's/^Boost=1/Boost=0/;s/^Fps=240/Fps=30/' $r/mad2patch.ini; go edited;;
own) printf 'Boost=0\r\nFps=45\r\n' > $r/mad2patch.ini; go own;;
txt) printf 'Boost=0\r\n' > $r/mad2patch.ini.txt; go txt;;
both) cp logs/ini_want.ini $r/mad2patch.ini; printf 'Boost=0\r\n' > $r/mad2patch.ini.txt; go both;;
locked) chmod a-w $r; go locked; chmod u+w $r;;
empty) : > $r/mad2patch.ini; go empty;;
esac; rm -rf "$g"; done
