#!/bin/bash
# protons.sh NAME "PROTON_FOLDER": the release file in another Proton with a new prefix of its own. First start as for somebody new (nothing saved, prefix made), then the usual second one: clips skipped, save loaded, resolution menu, closed. Inside slot.py
cd "$(dirname "$(readlink -f "$0")")/.."; [ -n "$MAD2SLOT" ] || exit 1; n=$1; export PROTON="$2/proton"; [ -e "$PROTON" ] || { echo "$n: no such Proton"; exit 1; }
mkdir -p test-pfx; [ -e "test-pfx/$n" ] && { echo "test-pfx/$n is there already"; exit 1; }; mkdir "test-pfx/$n"; export MAD2PFX=$PWD/test-pfx/$n PREFIX=$PWD/test-pfx/$n; R=$PWD/campaign/dll/r0711.dll
D="$PREFIX/pfx/drive_c/users/steamuser"
LIM=0 WD=+seh campaign/optquit.sh ${n}1 $R "38:Escape 40:Escape 42:Escape 49:Escape" 75 "20 36 46 58 70" 2>&1 | grep -v "cannot create\|No such file"
[ -e "$D/AppData/Local/Activision/Madagascar 2/Config.xml" ] && grep -oE 'resolution[^/]*' "$D/AppData/Local/Activision/Madagascar 2/Config.xml" | head -3
mkdir -p "$D/Documents/Activision/Madagascar 2"; cp fps/test-save "$D/Documents/Activision/Madagascar 2/save_game0"
LIM=0 WD=+seh campaign/optquit.sh ${n}2 $R "9:Escape 11:Escape 13:Escape 20.5:Escape 23.5:Return 27:Return 32:Right 33:Right 34.5:Return 38:Down 39.5:Return 43:BackSpace" 47 "7.5 19.5 26 31 36.5 42 45"
cat "$PREFIX/version" 2>/dev/null
