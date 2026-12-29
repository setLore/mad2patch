#!/usr/bin/env python3
"""moves.py NAME...: how far and fast the player went, and how even the drawn picture is"""
import sys; sys.dont_write_bytecode = True
from analyse import *
for n in sys.argv[1:]:
    r = load(n); k, f = r[r["kind"] == 0], r[r["kind"] == 1]
    if not len(k): print(n, "no player"); continue
    d = np.diff(k["act"], axis=0); s = np.hypot(d[:, 0], d[:, 2]); s = s[s < 2]; w = s / 1 * len(k) / (k["t"][-1] - k["t"][0])
    print(f"{n}: {k['t'][-1] - k['t'][0]:.0f} s, {len(f) / (k['t'][-1] - k['t'][0]):.0f} pictures/s, went {s.sum():.1f} m, speed 50/90/99%: {np.round(np.percentile(w, [50, 90, 99]), 2)}")
    e = np.diff(f["drawn"], axis=0); e = np.sqrt((e ** 2).sum(1)); t = np.diff(f["t"]); a = np.diff(f["act"], axis=0); on = np.convolve((np.sqrt((a ** 2).sum(1)) > 1e-3), np.ones(9), "same") > 0; on &= (e < 1) & (np.abs(f["drawn"][1:]).sum(1) > 0)
    if on.sum() > 20: print(f"    while moving: {100 * np.mean(e[on] < 1e-6):.0f}% of {on.sum()} pictures show no change")
    else: print("    drawn model not found")
