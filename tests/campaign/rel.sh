#!/bin/bash
# rel.sh CASE ...: the release file itself (RDLL=, else ../src/mad2patch.dll) in a fresh copy of the game, as a player gets it: intro, first menu (pictures at 8, 14, 24, 40 s), then the window is closed; crash at the end? (+seh)
# cases: int240 int30 full(Windowed=0) vsync ru pl cs. Inside slot.py, one place. Results: logs/camp/rel-CASE.txt, logs/rel_CASE*.png
cd "$(dirname "$(readlink -f "$0")")/.."; [ -n "$MAD2SLOT" ] || { echo "only inside fps/slot.py"; exit 1; }; R=${RDLL:-../src/mad2patch.dll}; mkdir -p logs/camp
for v in "$@"; do ini="" src=game-original lang=""
case $v in int240) ;; int30) ini="Fps=30";; full) ini="Windowed=0";; vsync) ini="VSync=1";; ru) src=other-versions/mad2RUSSIAN lang=ru ini="Fps=30";; pl) src=other-versions/mad2POLISH lang=pl;; cs) src=other-versions/mad2CZECH lang=cs ini="Fps=20";; *) echo "what is $v?"; continue;; esac
g=$PWD/test-rel-$v; O=logs/camp/rel-$v.txt; rm -rf "$g"; cp -a --reflink=auto "$src" "$g"; rm -f "$g"/rtplugins/mad2patch*; cp "$R" "$g/rtplugins/mad2patch.dll"; [ -n "$ini" ] && printf '[mad2patch]\r\n%s\r\n' "$ini" > "$g/rtplugins/mad2patch.ini"
rm -f logs/rel_$v*; python3 tools/setlang.py "$PREFIX" "$lang" >/dev/null
env HUD=0 DXVK="d3d9.maxFrameRate = 0" GAME="$g" SHOT="8 14 24 40" WINEDEBUG=+seh EXTRA="python3 $PWD/fps/closegame.py 43" timeout 70 python3 fps/run_test.py rel_$v 0 50 1 > $O 2>&1
[ -e "$g/rtplugins/mad2patch_crash.txt" ] && echo "$v: CRASH NOTE: $(head -c 300 "$g/rtplugins/mad2patch_crash.txt" | tr '\r\n' '  ')" >> $O; python3 tools/setlang.py "$PREFIX" "" >/dev/null; rm -rf "$g"
echo "$v: page faults at the end $(grep -c 'Unhandled page fault\|c0000005' logs/rel_$v.log), closing: $(tr '\n' ' ' < logs/close-rel_$v.txt 2>/dev/null | cut -c1-160), pictures $(ls logs/rel_$v*.png 2>/dev/null | wc -l)" | tee -a $O; done
