#!/usr/bin/env python3
"""landings.py NAME...: from MAD2PAD=land runs: how often the fall turns into a boost when landing from a double jump"""
import sys; sys.dont_write_bytecode = True
from analyse import *
def landings(n):
    r = load(n); k = r[r["kind"] == 0]; bad = np.flatnonzero(k["pos"][:, 1] < -5); k = k[:bad[0]] if len(bad) else k; t, y, a = k["t"].astype(float), k["pos"][:, 1], np.maximum(k["a"], 1e-4)
    d = np.diff(k["pos"], axis=0, prepend=k["pos"][:1]); w = np.hypot(d[:, 0], d[:, 2]) / a; vy = d[:, 1] / a; b = (k["b"] & 0x1000) > 0
    down = np.flatnonzero(b[1:] & ~b[:-1]) + 1; out = []
    for p, q in zip(down[:-1], down[1:]):
        if not .15 < t[q] - t[p] < .62: continue
        e = np.searchsorted(t, t[q] + 1.3); i = q + 3
        while i < e - 1 and not (vy[i - 1] < -4 and vy[i] > -3): i += 1      # first contact with the ground
        if i >= e - 1: continue
        j = np.searchsorted(t, t[i] + .12); before = np.median(w[i - 4:i]); top = np.sort(w[i:j])[-2]; out.append((t[q] - t[p], -vy[i - 1], before, top, (k["b"][i] >> 16)))
    return np.array(out)
if __name__ == "__main__":
    for n in sys.argv[1:]:
        o = landings(n); s = (o[:, 3] > o[:, 2] + 4) & (o[:, 3] < 60); m = len(o); p = s.mean(); e = 1.96 * np.sqrt(p * (1 - p) / m)
        print(f"{n}: {m} landings, {s.sum()} boosts = {100 * p:.1f}% +-{100 * e:.1f}; fall speed {np.median(o[:, 1]):.1f}, top speed of boosts {np.median(o[s, 3]) if s.any() else 0:.1f}")
