#!/usr/bin/env python3
"""mousemodel.py: movement each step gets from a mouse that moves evenly (600 and 330 counts a second), by fps: as it was, first fix (shared by the steps of a picture), second (each step its own 1/60 s). tick()'s rule copied by hand. No game."""
import random
TICK = 1 / 60
def run(fps, how, speed, jit=0, secs=60, seed=1):
    r = random.Random(seed); t = 0; base = -TICK; had = 0; rest = 0.0; out = []; T = []
    while t < secs:
        t += (1 / fps) * (1 + r.uniform(-jit, jit)); due = t - base; n = int(due / TICK + 1e-9)
        if 56 <= fps <= 67: n = 1; base = t - TICK      # as shipped: a step per picture
        n0 = n
        if n > 4: n = 4; base = t
        else: base += n * TICK
        if 56 <= fps <= 67: base = t
        for i in range(n):
            c = int(speed * t); new = c - had; had = c
            share = 1 if how == 0 else n - i if how == 1 else n - i + (t - base) / TICK
            rest += new; v = int(rest / share) if how == 3 else rest / share; rest -= v; out.append(v)
    return out[30:-30]
print("steps of 100 that count (> 5 counts) and counts turned per second: before | first fix | fractions | whole counts (final)")
for speed in (240, 330, 400, 600):
    for fps, jit in ((20, 0), (30, .1), (45, 0), (60, 0), (75, .1), (100, 0), (120, 0), (144, .1), (165, 0), (240, .1), (1000, .2)):
        o = []
        for h in (0, 1, 2, 3): x = run(fps, h, speed, jit); o.append(f"{100 * sum(v > 5 for v in x) / len(x):4.0f} {60 * sum(v for v in x if v > 5) / len(x):6.0f}")
        print(f"{speed:4}/s {fps:5}{'~' if jit else ' '} | " + " | ".join(o))
