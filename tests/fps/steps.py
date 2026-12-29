#!/usr/bin/env python3
"""steps.py RUN ... : seconds with more than 64 steps in logs/RUN.bin.sec: ms, steps, pictures, game time in ms (right if about 1000: the game ran steps without pictures, as shipped)"""
import struct, sys
for n in sys.argv[1:]:
    d = open(f'logs/{n}.bin.sec', 'rb').read(); r = [struct.unpack_from('<18i', d, i) for i in range(0, len(d) - 71, 72)]
    print(n, len(r), "s, game time / real time %.3f" % (sum(b[5] for b in r[1:]) / (r[-1][0] - r[0][0])), [(b[0], b[1], b[2], b[5]) for a, b in zip(r, r[1:]) if b[1] * 1000 > 66 * (b[0] - a[0])])
