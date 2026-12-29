#!/usr/bin/env python3
"""flash.py NAME...: brightness of the film logs/NAME.mkv, picture by picture, around its brightest moment"""
import subprocess, sys, numpy as np
for n in sys.argv[1:]:
    b = subprocess.run(["ffmpeg", "-loglevel", "error", "-i", f"logs/{n}.mkv", "-f", "rawvideo", "-pix_fmt", "gray", "-"], capture_output=True).stdout
    v = np.frombuffer(b, "u1").reshape(-1, 180, 320); m = v.mean((1, 2)); d = np.diff(m); i = int(np.argmax(d)); print(f"{n}: {len(v)} pictures, median {np.median(m):.0f}, brightest {m.max():.0f} at {m.argmax() / 60:.2f} s, biggest jump at {i / 60:.2f} s")
    print("   ", " ".join("%.0f" % x for x in m[max(0, i - 5):i + 60]))
