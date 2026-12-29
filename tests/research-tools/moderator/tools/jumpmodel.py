#!/usr/bin/env python3
"""jumpmodel.py LOG [SHOW]: Alex's jump and double jump, step by step, taken from a MAD2KJ run (cycle 140, first press step 50, k = 12..33), and what a landing on ground as high as the take-off does for every k:
over = how far below the ground the touching step would have ended (cm); boost if about 0.7..3.6. Then: how often does a hand (error sd ms, first press at any moment) hit such a gap, if the pad is read once per 1, 2, 3, 4 steps?"""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
C, lo, W = 140, 12, 22; r = load(sys.argv[1]); k = r[r["kind"] == 0]; P = k["pos"][:, 1].astype(float); y1, y2 = {}, {}
for c in range(len(P) // C):
    q = P[c * C:(c + 1) * C]; b = (k["b"][c * C:(c + 1) * C] & 0x1000) > 0; d = np.flatnonzero(b[1:] & ~b[:-1]) + 1; K = lo + c % W
    if len(d) < 2 or d[1] - d[0] != K or not q[d[0]] - q[d[0] - 1] > .1 or not q[d[1]] - q[d[1] - 1] > .05: continue
    for j in range(K): y1.setdefault(j, []).append(q[d[0] + j] - q[d[0] - 1])
    for j in range(70):
        if d[1] + j < C - 1 and (j < 28 or (q[d[1] + j] - q[d[1] + j - 1] < q[d[1] + j - 1] - q[d[1] + j - 2] - .001)): y2.setdefault(j, []).append(q[d[1] + j] - q[d[1] - 1])
        else: break
Y1 = np.array([np.median(y1[j]) for j in range(33)]); n2 = max(j for j in y2 if len(y2[j]) > 5); Y2 = np.array([np.median(y2[j]) for j in range(n2 + 1)])
print("jump: rises", round(Y1.max(), 3), "m, spread of the curve", round(max(np.ptp(np.percentile(y1[j], [5, 95])) for j in range(33)), 4), "| double jump: rises", round(Y2.max(), 3), "spread", round(max(np.ptp(np.percentile(y2[j], [5, 95])) for j in range(28)), 4), "steps known", n2)
B = {}
for K in range(8, 33):
    h = Y1[K - 1] + Y2; j = np.flatnonzero((h <= 0) & (np.arange(len(h)) > 10))
    if len(j): B[K] = -100 * h[j[0]]
print("over (cm) by k:", " ".join(f"{K}:{v:.1f}{'*' if .7 <= v <= 3.6 else ''}" for K, v in B.items()))
M = {K for K, v in B.items() if .7 <= v <= 3.6}; R = np.random.default_rng(1); N = 200000
for sd in (8, 12, 17, 25):
    out = []
    for g in (1, 2, 3, 4):
        best = (0, 0)
        for K in np.arange(10, 31, .5):
            t1 = R.random(N) * g; t2 = t1 + K + R.normal(0, sd * .06, N); kk = (np.ceil(t2 / g) - np.ceil(t1 / g)) * g; p = np.isin(kk, list(M)).mean(); best = max(best, (p, K))
        out.append(f"{60 // g} fps: {100 * best[0]:.0f} % (aim {best[1]:.1f} steps)")
    print(f"hand +-{sd} ms: " + ", ".join(out))
