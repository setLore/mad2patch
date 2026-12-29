#!/usr/bin/env python3
"""repeat.py CYCLE K NAME ...: how well the same double jump repeats itself: height above the ground a fixed number of steps after the second press (sd over all tries, cm), and game time of 40 steps in a row (sd, ms)"""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
C, K = map(int, sys.argv[1:3])
for n in sys.argv[3:]:
    r = load("moderator_" + n); k = r[r["kind"] == 0]; y = k["pos"][:, 1].astype(float); a = k["a"].astype(float); N = len(y) // C; Y = np.array([y[c * C:(c + 1) * C] - np.median(y[c * C:c * C + 6]) for c in range(N)])[1:]
    top = np.median(Y, axis=0); up = int(np.argmax(top)); out = []      # rows whose ground was the same and which really jumped twice
    ok = np.abs(Y[:, up] - top[up]) < .15; S = [100 * Y[ok][:, up + d].std() for d in (0, 5, 10, 15)]; s = np.convolve(a[200:], np.ones(40), "valid")[::40] * 1000
    fall = [round(100 * (Y[ok][:, up + 16] - Y[ok][:, up + 15]).mean(), 1)]
    print(f"{n:7} {ok.sum()} of {N - 1} tries; highest {top[up]:.3f} m at step {up}; sd of the height 0/5/10/15 steps after the top: " + " ".join(f"{x:.2f}" for x in S) + f" cm (fall per step there {fall[0]} cm); game time of 40 steps: mean {s.mean():.3f}, sd {s.std():.3f} ms")
