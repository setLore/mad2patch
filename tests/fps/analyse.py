#!/usr/bin/env python3
"""analyse.py NAME...: from logs/NAME.bin (run_test.py): ticks a second, their step, each jump's top speed sideways, and how even the drawn picture moves"""
import os, sys, numpy as np
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = np.dtype([("kind", "<u4"), ("t", "<f4"), ("a", "<f4"), ("pos", "<f4", 3), ("vel", "<f4", 3), ("drawn", "<f4", 3), ("eye", "<f4", 3), ("b", "<u4"), ("act", "<f4", 3)])
def load(n): b = open(f"{H}/logs/{n}.bin", "rb").read(); return np.frombuffer(b[:len(b) // T.itemsize * T.itemsize], T)
if __name__ == "__main__":
    for n in sys.argv[1:]:
        r = load(n)
        if not len(r): print(n, "empty"); continue
        k, f = r[r["kind"] == 0], r[r["kind"] == 1]; dur = r["t"][-1] - r["t"][0]
        print(f"{n}: {dur:.1f} s, {len(k) / dur:.1f} ticks/s, {len(f) / dur:.1f} pictures/s, step ms 1/50/99%:", np.round(np.percentile(k["a"], [1, 50, 99]) * 1000, 2))
        v = np.hypot(k["vel"][:, 0], k["vel"][:, 2]); d = np.diff(k["pos"], axis=0); w = np.hypot(d[:, 0], d[:, 2]) / np.maximum(k["a"][1:], 1e-4)
        down = np.flatnonzero((k["b"][1:] & 0x1000 > 0) & (k["b"][:-1] & 0x1000 == 0)) + 1; out = []
        for i in down:
            e = np.searchsorted(k["t"], k["t"][i] + .9); a = np.searchsorted(k["t"], k["t"][i] - .15)
            if e < len(k) and e > i + 5: out.append((k["t"][i], np.median(w[a:i]), np.percentile(w[i:e], 95), k["pos"][i:e, 1].max() - k["pos"][i, 1]))
        for o in out: print("   press at %6.2f: before %5.2f m/s, after up to %5.2f, rise %.2f" % o)
    if len(sys.argv) > 2:      # MAD2PAD=jump: how many second jumps gave the burst
        print()
        for n in sys.argv[1:]:
            r = load(n); k = r[r["kind"] == 0]; d = np.diff(k["pos"], axis=0); w = np.hypot(d[:, 0], d[:, 2]) / np.maximum(k["a"][1:], 1e-4)
            down = np.flatnonzero((k["b"][1:] & 0x1000 > 0) & (k["b"][:-1] & 0x1000 == 0)) + 1; second = [i for j, i in enumerate(down) if j and k["t"][i] - k["t"][down[j - 1]] < .6 and k["t"][i] < k["t"][-1] - .9]
            top = [np.percentile(w[i:np.searchsorted(k["t"], k["t"][i] + .9)], 95) for i in second]; up = [k["pos"][i:np.searchsorted(k["t"], k["t"][i] + .9), 1].max() - k["pos"][i, 1] for i in second]
            print(f"{n}: {len(second)} double jumps, {sum(t > 12 for t in top)} bursts ({', '.join('%.1f' % t for t in top if t > 9.2)}), second jump rises {np.median(up):.2f}")
