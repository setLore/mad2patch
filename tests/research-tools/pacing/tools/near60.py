#!/usr/bin/env python3
"""near60.py: the rule near 60 fps in the model: caps 54..70, quiet and restless machines, the window as it is and narrower ones. Changes between the modes in 10 minutes, unevenness, delay, steps a second"""
import subprocess, sys, re
from concurrent.futures import ThreadPoolExecutor
W = {"as it is": "0.0148:0.0158:0.0172:0.0178", "58.8-61.7, by the usual length": "0.0160:0.0162:0.0170:0.0173 est=30"}
if len(sys.argv) > 1: W = dict(x.split("=") for x in sys.argv[1:])
M = {"quiet": "noise=.1 draw=2", "restless": "noise=.3 draw=8 tick=1 spike=0.01:3", "hitches 40-120 ms each 5 s": "noise=.15 draw=3 hitch=5:40:120", "weak, near its limit": "noise=.25 draw=13 tick=1.5 gpu=8 spike=0.01:2"}
def run(a):
    c, w, m = a; v = [subprocess.run(["./model", f"cap={c}", *("win=" + W[w]).split(), f"seed={s}", *M[m].split()], capture_output=True, text=True).stdout for s in (1, 2, 3)]
    f = [[float(x) for x in re.findall(r"-?\d+\.?\d*", re.sub(r"9[59]%", "", y))] for y in v]; return [sum(x) / 3 for x in zip(*f)]
caps = [54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70]
with ThreadPoolExecutor(4) as ex:
    for m in M:
        print(f"\n{m}: per cap: steps/s | changes in 10 min | uneven rms, 99 % ms | press->any, all ms"); R = {(c, w): r for (c, w), r in zip([(c, w) for c in caps for w in W], ex.map(run, [(c, w, m) for c in caps for w in W]))}
        for c in caps: print(f"{c:4}", "   ||   ".join(f"{w}: {R[c, w][1]:6.2f} | {R[c, w][13]:5.1f} | {R[c, w][3]:5.2f} {R[c, w][5]:5.2f} | {R[c, w][8]:5.1f} {R[c, w][10]:5.1f}" for w in W))
