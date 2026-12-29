#!/usr/bin/env python3
"""hitch.py NAME ...: from NAME.bin.pace: the pictures around every long one (begin to begin over 60 ms): length ms / steps / mode, median over all hitches; steps in the second after it"""
import sys, numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, __file__.rsplit("/", 1)[0]); import pace
for n in sys.argv[1:]:
    r, hz = pace.load(n); b = r["begin"]; k = r["ticks"].astype(int); d = np.diff(b) * 1e3; h = np.flatnonzero((d > 60) & (d < 240)); h = h[(b[h] > b[0] + 6) & (h > 5) & (h < len(d) - 40)]
    if not len(h): print(n, "no hitches"); continue
    print(f"{n}: {len(h)} hitches, the long picture {np.median(d[h]):.1f} ms; the next pictures:")
    L = np.array([d[i + 1:i + 9] for i in h]); S = np.array([np.diff(k[i:i + 10])[0:9] for i in h]); F = np.array([r["fast"][i + 1:i + 10] for i in h]); A = np.array([r["a"][i + 1:i + 10] for i in h])
    print("    length ms:", np.round(np.median(L, 0), 2), "| most", np.round(L.max(0), 1)); print("    steps    :", S.mean(0).round(2), "| fixed steps in", F.mean(0).round(2), "| a", np.median(A, 0).round(2))
    t = np.array([np.searchsorted(b, b[i] + 1.0) for i in h]); t = np.minimum(t, len(k) - 1); print(f"    steps in the second from the start of the hitch: {np.mean(k[t] - k[h]):.1f}, changes of mode in all {np.sum(np.diff(r['fast']) != 0)}, ticks' work in the picture after the hitch {np.median((r['ticked'] - b)[h + 1]) * 1e3:.2f} ms")
