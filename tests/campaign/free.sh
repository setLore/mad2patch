#!/bin/bash
# free.sh "NAME|ENV ENV ..." ...: MartyRace with the settings given, one after the other (inside slot.py); says how far it came
cd "$(dirname "$(readlink -f "$0")")/.."
for c in "$@"; do n=${c%%|*}; e=${c#*|}; rm -f logs/main_$n.bin.*
r=$(env LEVEL=${LV:-MartyRace} HUD=0 DXVK="d3d9.maxFrameRate = 0" MAD2CAP=240 $e ${TASK:-} timeout $((${S:-26}+20)) python3 fps/run_test.py main_$n 0 ${S:-26} 1 "0:0:0:0;500:0:0:32767;2500:4096:0:32767;2600:0:0:32767" | tr '\n' ' ' | cut -c1-330)
python3 - $n "$e" "$r" <<'P'
import sys,os,numpy as np
n,e,r=sys.argv[1:]; b=f'logs/main_{n}.bin'
g=lambda f: open(b+f).read().split('\n')[:-1] if os.path.exists(b+f) else []
F=[[int(x,16) for x in l.split()] for l in g('.free')]; a=np.fromfile(b+'.sec','<i4') if os.path.exists(b+'.sec') else np.zeros(0,'<i4'); a=a[:len(a)//18*18].reshape(-1,18)
print(f"{n} [{e}]: seconds {len(a)}, steps/s {a[-4:-1,1].tolist() if len(a) else '-'}, sounds given back {F[-1][2] if F else '-'} of {F[-1][1] if F else '-'}, played {F[-1][3] if F else '-'}, last at {F[-1][0]/1000 if F else 0:.1f} s; handed {a[-1,13] if len(a) else '-'} alone {a[-1,15] if len(a) else '-'} gate waits {(int(a[-1,12])>>12)&65535 if len(a) else '-'}", "| CRASH "+r.split('CRASHED:')[1][:230] if 'CRASHED' in r else '', '| HANG REPORT' if os.path.exists(b+'.hang') else '')
P
done
