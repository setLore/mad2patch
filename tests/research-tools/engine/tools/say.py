#!/usr/bin/env python3
"""say.py FROM:TO[,FROM:TO...] FILE ... : what the runs of play.py show. Per part (seconds after the player appears): degrees the camera turned round the player and up/down, way of the player; then steps and pictures a second and stutters."""
import math, struct, sys
import os
parts = [tuple(float(y) for y in x.split(":")) for x in sys.argv[1].split(",")] if sys.argv[1] != "-" else []
for f in sys.argv[2:]:
    b = open(f, "rb").read(); R = [struct.unpack("<I17fI", b[i:i + 76][:4] + b[i + 4:i + 72] + b[i + 72:i + 76]) for i in range(0, len(b) - 75, 76)]
    # words: kind t a pos3 vel3 drawn3 eye3 buttons act3
    R = [struct.unpack("<I2f3f3f3f3fI3f", b[i:i + 76]) for i in range(0, len(b) - 75, 76)]
    if not R: print(f, "empty"); continue
    t0 = R[0][1]; S = [r for r in R if r[0] == 0]; D = [r for r in R if r[0] == 1]; name = os.path.basename(f)[7:-4]
    if "--raw" in os.environ.get("SAY", ""):
        for r in D[:: max(1, len(D) // 12)]: print("  raw", [round(x, 2) if isinstance(x, float) else x for x in r])
    out = []
    for a, c in parts:
        P = [r for r in D if a <= r[1] - t0 <= c]; tot = pit = 0; q = None; way = 0; last = None
        for r in P:
            v = [r[12 + k] - r[9 + k] for k in range(3)]; u = int(os.environ.get("UP", "2")); h = [v[k] for k in range(3) if k != u]
            if not any(r[9:12]): continue
            y = math.degrees(math.atan2(h[1], h[0])); z = math.degrees(math.atan2(v[u], math.hypot(*h)))
            if q: tot += (y - q[0] + 180) % 360 - 180; pit += z - q[1]
            if last: way += math.dist(last, r[3:6])
            q = (y, z); last = r[3:6]
        e = P[-1] if P else [0] * 19
        out.append(f"[{a:g}-{c:g}] turn {tot:8.1f} up {pit:6.1f} way {way:6.2f} end {e[3]:.2f},{e[4]:.2f},{e[5]:.2f}")
    T = [r[1] for r in S]; dt = T[-1] - T[0]; X = [r[1] for r in D]; g = [b - a for a, b in zip(X, X[1:])]
    print(f"{name:22} {len(S) / dt:7.3f} steps/s {len(D) / dt:7.1f} pictures/s over {dt:.1f} s, game time {sum(r[2] for r in S[1:]) / dt:.4f} of real, gaps >50 ms: {sum(x > .05 for x in g)} ({sum(x for x in g if x > .05) * 1000:.0f} ms)")
    for o in out: print("   ", o)
