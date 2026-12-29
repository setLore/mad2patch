#!/usr/bin/env python3
"""even.py NAME ...: how evenly the time shown on the screen moves from picture to picture (ticks so far + part of the way, against the picture's length), last 8 s of a test log"""
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0]); sys.dont_write_bytecode = True; import analyse, numpy as np
for n in sys.argv[1:]:
    x = analyse.load(n); x = x[x["t"] > x["t"].max() - 8]; k = np.cumsum(x["kind"] == 0); m = x["kind"] == 1; s = np.diff((k[m] + x["a"][m].astype(float)) * 1000 / 60); d = np.diff(x["t"][m].astype(float)) * 1000
    print(f"{n:14} {(m.sum() - 1) / max(1e-9, float(np.ptp(x["t"][m]))):5.0f} pictures/s: shown time per picture {np.median(s):6.2f} ms, 1..99 %: {np.percentile(s, 1):6.2f} .. {np.percentile(s, 99):6.2f}, off by {np.sqrt(np.mean((s - s.mean()) ** 2)):5.2f} | length of the pictures 1..99 %: {np.percentile(d, 1):5.2f} .. {np.percentile(d, 99):5.2f}")
