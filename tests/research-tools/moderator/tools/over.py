#!/usr/bin/env python3
"""over.py CYCLE KMIN KMAX NAME ...: MAD2KJ runs next to each other: for every k how far (cm) below the ground the touching step would have ended, B = boost"""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
C, lo, hi = map(int, sys.argv[1:4]); T = {}; W = hi - lo + 1
for n in sys.argv[4:]:
    r = load("moderator_" + n); k = r[r["kind"] == 0]; P = k["pos"].astype(float); a = np.maximum(k["a"].astype(float), 1e-4); v = np.diff(P, axis=0, prepend=P[:1]) / a[:, None]; w = np.hypot(v[:, 0], v[:, 2]); y = v[:, 1]; al = []
    for c in range(len(P) // C):
        K = lo + c % W
        for i in range(c * C + 52 + K, (c + 1) * C - 9):
            if y[i] > -3 and y[i - 1] < -1 and y[i - 2] < -8 and abs(y[i - 2] - y[i - 3]) < 1.5:
                full = 2 * y[i - 2] - y[i - 3]; o = 100 * (y[i - 1] - full) * a[i - 1]; b = np.sort(w[i:i + 8])[-2] - np.median(w[i - 4:i - 1]) > 3; T.setdefault(K, {}).setdefault(n, []).append((o, b)); al.append((o, b)); break
    al = np.array(al); s = al[al[:, 1] > 0][:, 0]; print(f"{n:9} {len(al)} landings, {len(s)} boosts; over of boosts {np.round([s.min(), s.max()], 2) if len(s) else ''}; step mean {1000 * k['a'].astype(float)[200:].mean():.4f} ms, sd {1000 * k['a'].astype(float)[200:].std():.3f}")
for K in sorted(T): print(f"k {K}: " + "  | ".join(f"{n} " + " ".join(f"{o:.1f}{'B' if b else ''}" for o, b in T[K].get(n, [])[:12]) for n in sys.argv[4:]))
