#!/usr/bin/env python3
"""garb.py OUT.png LOG.garb ...: the worst in-between pictures (MAD2GARB), one row each: before, between, after, twice as large; the dots neither neighbour has marked in the fourth"""
import struct, sys, os, numpy as np; from PIL import Image, ImageDraw
W, H = 256, 144; N = W * H * 4; Z = 20 + 3 * N; rows = []; most = int(os.environ.get("N", 8))
for f in sys.argv[2:]:
    d = open(f, "rb").read(); R = []
    for i in range(0, len(d) - Z + 1, Z):
        s, p, n, m, w = struct.unpack_from("<4if", d, i); R.append((w, s, p, n, m, [np.frombuffer(d, np.uint8, N, i + 20 + k * N).reshape(H, W, 4)[:, :, 2::-1] for k in range(3)]))
    R.sort(key=lambda r: -r[0]); print(os.path.basename(f)[4:-9], [(r[1], r[2], r[3], r[4], round(r[0], 1)) for r in R[:most]]); rows += [(os.path.basename(f)[4:-9],) + r for r in R[:most]]
S = Image.new("RGB", (4 * 322, 192 * len(rows)))
def miss(b, a):
    g = lambda x: (x[:, :, 0].astype(int) + 2 * x[:, :, 1] + x[:, :, 2]) // 4; b, a = g(b), g(a); best = np.full(b.shape, 999)
    for y in range(-2, 3):
        for x in range(-2, 3): best = np.minimum(best, abs(b - np.roll(a, (y, x), (0, 1))))
    return best >= 40
for j, (n, w, s, p, dots, m, P) in enumerate(rows):
    q = P[1] // 3; q = q.copy(); q[miss(P[1], P[0]) & miss(P[1], P[2])] = (255, 0, 0)
    for k, x in enumerate(P + [q]): S.paste(Image.fromarray(x.copy()).resize((320, 180), Image.BILINEAR), (k * 322, j * 192 + 11))
    ImageDraw.Draw(S).text((2, j * 192), f"{n} step {s} part {p / 1000} dots {dots} mean {m / 10}", fill=(255, 255, 0))
S.save(sys.argv[1])
