"""lockfilm.py FROM TO RUN...: runs with MAD2PICS=n:from:to: for every step the mean brightness of the picture's lower half and, against the first run, the mean difference. Steps count from the level's start as in lockpics.py"""
import sys; import numpy as np; import lockpics as P
a, b, R = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3:]; L = [P.load(r) for r in R]; base = L[0]
for t in range(a, b):
    o = []
    for (A, p) in L:
        k = [x for x in p if x[1] == t]
        if not k: o.append("      -      "); continue
        k = max(k); y = A["px"][p[k][0][1]][..., :3].astype(int); s = f"{y[72:].mean():5.0f}"
        z = base[1].get(k); s += f" {np.abs(y - base[0]['px'][z[0][1]][..., :3].astype(int)).mean():6.1f} " if z else "    ?   "; o.append(s)
    print(t, " | ".join(o))
