#!/usr/bin/env python3
"""speed.py NAME ...: logs/moderator_NAME.bin: how fast does the game run? In the seconds 3.2..7.6 after the player appears: game time (steps with the game's own limits 1/120..1/20 s) per real time, steps and pictures a second, way run in the 4 s with the stick held, pictures without / with 1 / 2 / 3+ steps"""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
A, B = 3.7, 7.5
for n in sys.argv[1:]:
    r = load("moderator_" + n); t = r["t"].astype(float); t = t - t[0]; k = r["kind"] == 0; a = np.clip(r["a"].astype(float), 1 / 120, .05)
    i = np.flatnonzero(k & (t >= A))[0]; j = np.flatnonzero(k & (t >= B))[0]; real = t[j] - t[i]; m = k.copy(); m[:i + 1] = False; m[j + 1:] = False
    p = r["pos"][m].astype(float); way = np.hypot(*(np.diff(p, axis=0)[:, [0, 2]].T)).sum(); pics = (~k)[i:j].sum(); x = np.flatnonzero(~k[i:j]); per = np.diff(x) - 1; f = np.diff(t[i:j][~k[i:j]]) * 1000
    print(f"{n:9} game time per real time {a[m].sum() / real:6.3f}   steps/s {m.sum() / real:6.1f}   pictures/s {pics / real:6.1f}   way {way / real:6.2f} m per real second   steps in a picture 0/1/2/3+: {[int((per == q).sum()) for q in (0, 1, 2)] + [int((per > 2).sum())]}   picture times ms 5/50/95 %: {np.round(np.percentile(f, [5, 50, 95]), 1)}   step ms min/max {1000 * r['a'][m].min():.2f}/{1000 * r['a'][m].max():.2f}")
