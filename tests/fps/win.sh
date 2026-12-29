#!/bin/bash
# win.sh: two window tests side by side (A=, B= settings; PADA=, PADB= pads; T= seconds; LV= level; WB=0: B in full screen as shipped; SIZE=1920x1080 screen; WA="WM=script" other window manager for A), then logs/wA|wB.bin.win; pictures: sheet2.py -> logs/cmp.png
cd "$(dirname "$(readlink -f "$0")")/.."; S="${SHOT:-16 19.5 23 28}"; rm -f logs/wA* logs/wB*
(env MAD2WIN=1 $WA $A LEVEL=${LV:-Waterhole} PREFIX=${PREA:-$PWD/test-prefix} SHOT="$S" timeout $((${T:-33}+12)) python3 fps/run_test.py wA 240 ${T:-33} 1 "${PADA:-0:0:0:0}" | cut -c1-500 | head -5) &
(env MAD2WIN=${WB:-1} $B LEVEL=${LV:-Waterhole} PREFIX=${PREB:-$PWD/test-prefix-c} SHOT="$S" timeout $((${T:-33}+12)) python3 fps/run_test.py wB 240 ${T:-33} 1 "${PADB:-0:0:0:0}" | cut -c1-500 | head -5) & wait
rm -rf test-lv; for n in wA wB; do echo "== $n"; [ -e logs/$n.bin.win ] || continue; grep -a list logs/$n.bin.win | tr -d '\r' | tr '\n' ' '; echo; grep -av list logs/$n.bin.win | tr -d '\r' | awk '{t=$0; sub(/^[0-9]+ /,"",t); sub(/ ticks [0-9]+/,"",t); if(t!=l) print; l=t}' | head -${LINES_:-30}; done
for q in test-prefix test-prefix-c; do grep -oh 'Screen[A-Za-z]*">[0-9]*' $q/pfx/drive_c/users/steamuser/AppData/Local/Activision/Mad*/Config.xml | tr '\n' ' '; echo; done
python3 -c "
from PIL import Image
o=Image.new('RGB',(1640,620),'red')
for r,n in enumerate(('wA','wB')):
  for k,s in enumerate(('','-2','-3','-4')):
    try: i=Image.open(f'logs/{n}{s}.png').convert('RGB')
    except Exception as e: print(n+s,'none'); continue
    print(n+s,i.size,end='; '); i.thumbnail((400,300)); o.paste(i,(k*410,r*310))
o.save('logs/cmp.png')"
