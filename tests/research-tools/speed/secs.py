#!/usr/bin/env python3
"""secs.py NAME ...: second by second: steps, pictures, us per picture for drawing, showing, steps (NAME.bin.prof)"""
import sys, numpy as np; H = "."
for f in sys.argv[1:]:
    v = np.frombuffer(open(f"{H}/logs/{f}.bin.prof", "rb").read(), "<i4"); v = v[:len(v) // 17 * 17].reshape(-1, 17).astype(float); p = np.maximum(v[:, 13], 1)
    print(f, "pictures/s:", " ".join(f"{a:.0f}" for a in v[:, 13] / v[:, 16] * 1e6)); print("   draw us:", " ".join(f"{a:.0f}" for a in v[:, 2] / p / 1000)); print("   of it show us:", " ".join(f"{a:.0f}" for a in v[:, 7] / p / 1000)); print("   us a step:", " ".join(f"{a:.0f}" for a in v[:, 10] / np.maximum(v[:, 14], 1) / 1000)); print("   steps/s:", " ".join(f"{a:.0f}" for a in v[:, 14] / v[:, 16] * 1e6))
