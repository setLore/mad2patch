#!/bin/bash
# hudtest.sh: two runs side by side without DXVK's own limit, VSync setting and counter (A=, B= settings, T= seconds, SHOT=, PADA=, PADB=): pictures and steps a second, how even they are -> logs/hA*, logs/hB*, corners in logs/cmp.png
cd "$(dirname "$(readlink -f "$0")")/.."; export HUD=0 DXVK="${DXVK:-d3d9.maxFrameRate = 0}" SHOT="${SHOT:-14 19}" LEVEL=${LEVEL:-Waterhole}; rm -f logs/hA* logs/hB*
(env $A PREFIX=$PWD/test-prefix timeout $((${T:-22}+12)) python3 fps/run_test.py hA 0 ${T:-22} 1 "${PADA:-0:0:0:0}" | cut -c1-700) &
(env $B PREFIX=$PWD/test-prefix-c timeout $((${T:-22}+12)) python3 fps/run_test.py hB 0 ${T:-22} 1 "${PADB:-0:0:0:0}" | cut -c1-700) & wait; rm -rf test-lv
python3 - <<'P'
import sys; sys.path.insert(0,'fps'); sys.dont_write_bytecode=True; import numpy as np, analyse, os
from PIL import Image
o=Image.new('RGB',(1500,700),'red')
for r,n in enumerate(('hA','hB')):
  try:
    x=analyse.load(n); e=x['t'].max(); x=x[x['t']>e-6]; f=x[x['kind']==1]['t'].astype(float); k=x[x['kind']==0]; d=np.diff(f)*1000
    print(n,f"last 6 s: pictures/s {len(f)/6:.1f}, steps/s {len(k)/6:.1f}, step ms {np.median(k['a'])*1000:.2f}; ms between pictures 1/50/99%:",np.round(np.percentile(d,[1,50,99]),2))
  except Exception as q: print(n,q)
  for j,s in enumerate(('','-2','-3','-4')):
    if os.path.exists(f'logs/{n}{s}.png'):
      i=Image.open(f'logs/{n}{s}.png').convert('RGB'); print('  ',n+s,i.size); c=i.crop((0,0,370,110)); o.paste(c,(j*375,r*350)); i.thumbnail((370,230)); o.paste(i,(j*375,r*350+115))
o.save('logs/cmp.png')
P
