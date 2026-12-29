#!/bin/bash
# lowtest.sh CAP_A CAP_B: two runs side by side at low fps (GA=, GB= game folders, A=, B= settings, LEVEL=, PAD=, T=): pictures and steps a second, length of the steps, how evenly the player moves on the screen
cd "$(dirname "$(readlink -f "$0")")/.."; export HUD=0 DXVK="d3d9.maxFrameRate = 0" LEVEL=${LEVEL:-Waterhole}; rm -f logs/lA* logs/lB*; T=${T:-22}; P=${PAD:-0:0:0:32767;4000:0:32767:0;8000:0:0:-32767;12000:0:-32767:0;16000:loop}
(env $A MAD2CAP=$1 GAME=${GA:-$PWD/test-hook} PREFIX=$PWD/test-prefix timeout $((T+12)) python3 fps/run_test.py lA 0 $T 1 "$P" | grep CRASH) &
(env $B MAD2CAP=$2 GAME=${GB:-$PWD/test-hook} PREFIX=$PWD/test-prefix-c timeout $((T+12)) python3 fps/run_test.py lB 0 $T 1 "$P" | grep CRASH) & wait; rm -rf test-lv
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0,'fps'); sys.dont_write_bytecode=True; import numpy as np, analyse
for n,c in zip(('lA','lB'),sys.argv[1:]):
  try:
    x=analyse.load(n); e=x['t'].max(); x=x[(x['t']>e-8)]; k=x[x['kind']==0]; f=x[x['kind']==1]; d=max(e-x['t'].min(),1e-3)
    m=np.diff(f['t'].astype(float))*1000; p=np.linalg.norm(np.diff(f['drawn'],axis=0),axis=1); v=p/np.maximum(m,1e-3)*1000; g=v[(v>2)&(v<20)]
    print(f"{n} cap {c}: pictures/s {len(f)/d:.1f}, steps/s {len(k)/d:.1f}, game time per second {k['a'].sum()/d:.3f}, step ms 1/50/99% {np.round(np.percentile(k['a'],[1,50,99])*1000,1)}, player on screen m/s 5/50/95% {np.round(np.percentile(g,[5,50,95]),1) if len(g)>5 else '-'}")
  except Exception as q: print(n,q)
P
