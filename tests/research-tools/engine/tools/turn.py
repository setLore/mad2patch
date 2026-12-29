#!/usr/bin/env python3
"""turn.py FILE ...: how the camera turned in each step while the test mouse moves evenly. W="from:to,..." = seconds after the player appears, RUN="from:to" = the part with W held (default: last2.sh)."""
import math, os, struct, sys
g = lambda n, d: [tuple(map(float, x.split(":"))) for x in os.environ.get(n, d).split(",")]
for f in sys.argv[1:]:
    b = open(f, "rb").read(); R = [struct.unpack("<I2f3f3f3f3fI3f", b[i:i + 76]) for i in range(0, len(b) - 75, 76)]; t0 = R[0][1]; S = [r for r in R if r[0] == 0]; D = [r for r in R if r[0] == 1]; o = f"{os.path.basename(f)[7:-4]:12}"
    for a, c in g("W", "3.4:5.9,7.4:9.4,10.9:12.4,14.1:15.6"):
        P = [r for r in S if a <= r[1] - t0 <= c]; y = [math.degrees(math.atan2(r[14] - r[5], r[12] - r[3])) for r in P]; d = [-((q - p + 180) % 360 - 180) for p, q in zip(y, y[1:])]; n = len(d); m = sum(d) / n
        s = math.sqrt(sum((x - m) ** 2 for x in d) / n); o += f" | {m * 60:6.1f} deg/s, spread {s:4.2f}, turned in {100 * sum(abs(x) > .5 for x in d) / n:3.0f} % of steps"
    a, c = g("RUN", "13.3:16.2")[0]; w = [r for r in D if a <= r[1] - t0 <= c]; print(o, f"| ran {sum(math.dist(p[9:12], q[9:12]) for p, q in zip(w, w[1:])):.2f} m, end {w[-1][9]:.1f},{w[-1][11]:.1f}")
