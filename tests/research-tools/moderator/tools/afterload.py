#!/usr/bin/env python3
"""afterload.py SECONDS SETTING ...: from logs/engine_load_SETTING_ROUND.bin (engine's loads.py): how much game time is played in the first SECONDS after a level is there, against real time (ms ahead (+) or behind (-)), and the long pictures"""
import glob, os, re, sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
W = float(sys.argv[1]); P = os.environ.get("PRE", "engine_load_"); all_ = {}
for s in sys.argv[2:]:
    for f in sorted(glob.glob(f"{H}/logs/{P}{s}_*.bin")):
        n = os.path.basename(f)[:-4]; r = load(n); k = r[r["kind"] == 0]; t = k["t"].astype(float); a = np.clip(k["a"].astype(float), 1 / 120, .05); q = None
        for l in open(f + ".asked"):
            w = l.split()
            if w[0] != "loaded": q = (w[0], int(w[-1])); continue
            if not q: continue
            t1 = int(w[1]) / 1000; i = np.searchsorted(t, t1 - .001); j = np.searchsorted(t, t1 + W)
            if j - i < 20: q = None; continue
            real = t[j - 1] - t[i]; game = a[i + 1:j].sum(); d = np.diff(t[i:j]); 
            all_.setdefault(q[0], {}).setdefault(s, []).append((1000 * (game - real), t[i] - t1, [round(1000 * x) for x in d if x > .045][:8], j - i - 1 - 60 * real)); q = None
for l, d in all_.items():
    print(l)
    for s, v in d.items(): print(f"   {s:8}", "  ".join(f"{x[0]:+6.0f} ms (first step {1000 * x[1]:.0f} ms after, steps {x[3]:+.1f}, long {x[2]})" for x in v))
print("mean ms per level:", {s: round(float(np.mean([x[0] for d in all_.values() if all(k in d for k in sys.argv[2:]) for x in d[s]])), 1) for s in sys.argv[2:]})
