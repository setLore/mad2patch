#!/bin/bash
# stall.sh "GATE VALUES" "RUN NUMBERS" [PREFIX]: forces the sound crash (MartyRace): a second thread stops sounds, the main one stands still now and then. MAD2GATE=0 = without the gate (crashes), 1 = with it
cd "$(dirname "$(readlink -f "$0")")/.."
for g in $1; do for i in $2; do
env LEVEL=MartyRace HUD=0 DXVK="d3d9.maxFrameRate = 0" MAD2CAP=240 MAD2RACE=3:7 MAD2STALL=92:106:6 MAD2GATE=$g GAME=$PWD/test-hook PREFIX=$PWD/test-prefix$3 timeout 45 python3 fps/run_test.py st_g${g}_$i 0 26 1 "0:0:0:0;500:0:0:32767;2500:4096:0:32767;2600:0:0:32767" | head -5 | tr '\n' ' ' | cut -c1-260; echo
python3 - st_g${g}_$i <<'P'
import numpy as np, sys
a=np.fromfile(f'logs/{sys.argv[1]}.bin.sec','<i4'); a=a[:len(a)//18*18].reshape(-1,18)
if len(a): r=int(a[-1,12]); print(sys.argv[1],'seconds',len(a),'stalls',r&4095,'gate waits',(r>>12)&65535,'hooks',r>>28&7,'handed',a[-1,13],'alone',a[-1,15],'steps/s',a[-6:-1,1].tolist())
P
done; done
