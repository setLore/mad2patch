#!/usr/bin/env python3
"""phase.py NAME ...: from a log of the test build: which parts of the way (a) the pictures show, the last picture before each tick, how long since the tick before (picture begin is not logged, so t = end of drawing)"""
import os, sys, numpy as np
H = "."
T = np.dtype([("kind", "<u4"), ("t", "<f4"), ("a", "<f4"), ("pos", "<f4", 3), ("vel", "<f4", 3), ("drawn", "<f4", 3), ("eye", "<f4", 3), ("b", "<u4"), ("act", "<f4", 3)])
def load(n): b = open(f"{H}/logs/{n}.bin", "rb").read(); return np.frombuffer(b[:len(b) // T.itemsize * T.itemsize], T)
if __name__ == "__main__":
    for n in sys.argv[1:]:
        r = load(n)
        if len(r) < 100: print(n, "short"); continue
        k = r["kind"] == 0; pic = r[~k]; dur = r["t"][-1] - r["t"][0]; a = pic["a"]
        ticks_before = np.cumsum(k)[~k]; lastpic = np.flatnonzero(np.diff(ticks_before) > 0); al = a[lastpic]; af = a[lastpic[:-1] + 1]
        sec = (pic["t"] - r["t"][0]).astype(int); ph = [np.median(af[(sec[lastpic[:-1] + 1] == s)]) if (sec[lastpic[:-1] + 1] == s).any() else -1 for s in range(int(dur))]
        print(f"{n:22} {dur:5.1f} s {k.sum() / dur:6.2f} ticks/s {len(pic) / dur:6.1f} pictures/s  mean a {a.mean():.3f}  first a after a tick 5/50/95 %: {np.percentile(af, [5, 50, 95]).round(3)}  last before: {np.percentile(al, [5, 50, 95]).round(3)}")
        print("    first a, second by second:", " ".join(f"{x:.2f}" for x in ph[:60]))
