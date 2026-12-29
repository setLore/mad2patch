#!/usr/bin/env python3
"""trace.py NAME CYCLE NR [FROM TO]: one cycle of a MAD2KJ run, step by step: height, speed up, speed sideways, button"""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
n, C, c = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); a, b = (int(x) for x in sys.argv[4:6]) if len(sys.argv) > 4 else (40, C)
r = load("moderator_" + n); k = r[r["kind"] == 0][c * C:(c + 1) * C]; P = k["pos"].astype(float); v = np.diff(P, axis=0, prepend=P[:1]) / np.maximum(k["a"], 1e-4)[:, None]
print(" ".join(f"{m}:{P[m][1]:.3f}/{v[m][1]:+.1f}/{np.hypot(v[m][0], v[m][2]):.1f}{'*' if k['b'][m] & 0x1000 else ''}" for m in range(a, b)))
