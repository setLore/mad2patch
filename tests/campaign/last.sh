#!/bin/bash
# last.sh PART: menu (the release file with the real keyboard in all four versions: clips skipped, a save loaded, video menu, closed), ru (lockstep in Russian). Inside slot.py, one place
cd "$(dirname "$(readlink -f "$0")")/.."; [ -n "$MAD2SLOT" ] || exit 1; R=$PWD/campaign/dll/r1.dll T=$PWD/campaign/dll/t1.dll
K="9:Escape 11:Escape 13:Escape 20.5:Escape 23.5:Return 27:Return 32:Right 33:Right 34.5:Return 38:Down 39.5:Return 43:BackSpace"; P="7.5 19.5 26 31 36.5 42 45"
case $1 in
rumenu) LIM=0 SRC=other-versions/mad2RUSSIAN LNG=ru campaign/optquit.sh ru $R "$K" 47 "$P"; python3 campaign/oqsheet.py ru "$P";;
menu) LIM=0 campaign/optquit.sh int $R "$K" 47 "$P"; for v in RUSSIAN:ru POLISH:pl CZECH:cs; do LIM=0 SRC=other-versions/mad2${v%:*} LNG=${v#*:} campaign/optquit.sh ${v#*:} $R "$K" 47 "$P"; done; for v in int ru pl cs; do python3 campaign/oqsheet.py $v "$P"; done;;
ru) g=$PWD/test-ru; rm -rf $g; cp -a --reflink=auto other-versions/mad2RUSSIAN $g; cp $T $g/rtplugins/mad2patch.dll; python3 tools/setlang.py "$PREFIX" ru >/dev/null; env GAME=$g TAG=ruend STEPS=1500 SECS=60 PICS= MODES="ref 240 30 0" python3 fps/lockrun.py Waterhole::5 Prepare2Launch::5 MartyRace::5 IslandFever::5; python3 tools/setlang.py "$PREFIX" "" >/dev/null; rm -rf $g;;
esac
