#!/usr/bin/env python3
"""phase.py LOG[:CYCLE] ...: which landings give a boost? For every landing from a fall of > 8 m/s: c = how much of a whole step's fall the step that touches the ground still made (1 = it ended just at the ground, 0 = it touched at once). Boost = sideways speed afterwards > before + 3 m/s."""
import sys; import numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); from analyse import *
R = []
for n in sys.argv[1:]:
    r = load(n); k = r[r["kind"] == 0]; P = k["pos"].astype(float); a = np.maximum(k["a"].astype(float), 1e-4); v = np.diff(P, axis=0, prepend=P[:1]) / a[:, None]; w = np.hypot(v[:, 0], v[:, 2]); y = v[:, 1]
    i = 5
    while i < len(P) - 12:
        if y[i] > -3 and y[i - 1] < -1 and y[i - 2] < -8 and y[i - 3] < -7 and abs(y[i - 2] - y[i - 3]) < 1.5 and w[i - 4:i + 8].max() < 40:      # i - 1: the step that touches, i - 2: the last whole one
            full = 2 * y[i - 2] - y[i - 3]; R.append((y[i - 1] / full, np.sort(w[i:i + 8])[-2] - np.median(w[i - 4:i - 1]) > 3, np.median(w[i - 4:i - 1]), y[i - 2])); i += 10
        i += 1
R = np.array(R); c, B = R[:, 0], R[:, 1] > 0; print(len(R), "landings,", int(B.sum()), "boosts"); e = np.linspace(0, 1.1, 23)
print("c: boosts/landings  " + "  ".join(f"{a:.2f}: {int(B[(c >= a) & (c < b)].sum())}/{int(((c >= a) & (c < b)).sum())}" for a, b in zip(e[:-1], e[1:]) if ((c >= a) & (c < b)).any()))
m = R[:, 2] > 2; print("with > 2 m/s sideways: " + "  ".join(f"{a:.2f}: {int(B[m & (c >= a) & (c < b)].sum())}/{int((m & (c >= a) & (c < b)).sum())}" for a, b in zip(e[:-1], e[1:]) if (m & (c >= a) & (c < b)).any()))
