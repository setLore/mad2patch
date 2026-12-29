#!/bin/bash
# hudcost.sh "SETTINGS" ...: one run after the other (nothing side by side), no cap: pictures a second in the last 5 s, for what the line in the corner costs
cd "$(dirname "$(readlink -f "$0")")/.."; export HUD=0 DXVK="d3d9.maxFrameRate = 0" SIZE=1920x1080 LEVEL=${LEVEL:-Waterhole} MAD2CAP=0 MAD2WIN=1 MAD2RES=2000:20 PREFIX=$PWD/test-prefix; i=0
for s in "$@"; do i=$((i+1)); env $s timeout 30 python3 fps/run_test.py hc$i 0 ${T:-17} 1 "0:0:0:0" >/dev/null
python3 -B - "$i" "$s" <<'P'
import sys; sys.path.insert(0,'fps'); import numpy as np, analyse
x=analyse.load('hc'+sys.argv[1]); e=x['t'].max(); x=x[x['t']>e-5]; w=float(e-x['t'].min()); f=x[x['kind']==1]['t'].astype(float); k=x[x['kind']==0]; d=np.diff(f)*1000
print(f"{sys.argv[2]:30s} {len(f)/w:7.1f} pictures/s = {np.median(d):.3f} ms each (99%: {np.percentile(d,99):.2f}), over {w:.1f} s, steps/s {len(k)/w:.1f}")
P
done; rm -rf test-lv
