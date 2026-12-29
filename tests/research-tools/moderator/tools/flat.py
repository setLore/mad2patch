#!/usr/bin/env python3
"""flat.py LOG ...: where is the ground flat? Ground heights from runs (steps with nearly no vertical speed), 1 m cells; prints the largest patches whose heights differ by < 3 cm. LOG = name in logs/ without .bin"""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
G = {}
for n in sys.argv[1:]:
    r = load(n); k = r[r["kind"] == 0]; P = k["pos"].astype(float); d = np.diff(P, axis=0, prepend=P[:1]); w = np.hypot(d[:, 0], d[:, 2]); ok = (np.abs(d[:, 1]) < .02) & (w < .3); ok &= np.roll(ok, 1) & np.roll(ok, 2) & np.roll(ok, -1)
    for x, y, z in P[ok]: G.setdefault((int(np.floor(x)), int(np.floor(z))), []).append(y)
C = {c: (np.median(v), np.ptp(np.percentile(v, [5, 95]))) for c, v in G.items() if len(v) >= 3}; seen = set(); out = []
for c in C:
    if c in seen or C[c][1] > .03: continue
    q, S = [c], {c}; seen.add(c)
    while q:
        a = q.pop()
        for e in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            b = (a[0] + e[0], a[1] + e[1])
            if b in C and b not in seen and C[b][1] <= .03 and abs(C[b][0] - C[c][0]) < .03: seen.add(b); S.add(b); q.append(b)
    out.append((len(S), c, round(C[c][0], 2), min(x for x, _ in S), max(x for x, _ in S), min(z for _, z in S), max(z for _, z in S)))
print(len(C), "cells;", sum(v[1] <= .03 for v in C.values()), "level in themselves"); [print("cells %d around %s, height %s, x %d..%d, z %d..%d" % o) for o in sorted(out, reverse=True)[:6]]
