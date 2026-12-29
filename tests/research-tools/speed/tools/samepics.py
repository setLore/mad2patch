#!/usr/bin/env python3
"""samepics.py A B ...: pairs of runs with MAD2PICS: are the pictures of the same step equal to the last bit? (fps/lockpics.py asks only whether they look different)"""
import sys; sys.path.insert(0, "./fps"); sys.dont_write_bytecode = True; import lockpics, numpy as np
for x, y in zip(sys.argv[1::2], sys.argv[2::2]):
    (A, pa), (B, pb) = lockpics.load(x), lockpics.load(y); n = eq = 0; worst = []
    for k in sorted(pa.keys() & pb.keys()):
        for (na, i), (nb, j) in zip(pa[k], pb[k]):
            d = np.abs(A["px"][i].astype(int) - B["px"][j]); n += 1; eq += not d.any(); worst.append((int(d.max()), round(float((d.max(2) > 0).mean() * 100), 1), k))
    first = next((w[2] for w in worst if w[0]), None); worst.sort(reverse=True); print(f"{x} / {y}: {n} pictures, {eq} equal to the last bit; first unequal (level, step) {first}; worst (difference of 255, % of points, (level, step)): {worst[:3]}")
