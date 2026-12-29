#!/usr/bin/env python3
"""prof.py NAME...: from logs/brk_NAME.bin.prof, a line for every few seconds: pictures/s and microseconds per picture: drawing by the game, showing (Present + follow), waiting, step, own work"""
import struct, sys
for n in sys.argv[1:]:
    d = open(f"./logs/brk_{n}.bin.prof", "rb").read(); R = [struct.unpack_from("<17i", d, i) for i in range(0, len(d) - 67, 68)]; print("==", n, len(R))
    for i, r in enumerate(R):
        if i % 2 or not r[13]: continue
        p = r[13]; print(f"{i:3} s {p / (r[16] / 1e6):5.0f} pics/s | draw {r[2] / p / 1000:6.0f} us show {r[7] / p / 1000:6.0f} wait {r[8] / p / 1000:6.0f} step {r[10] / p / 1000:5.0f} own {(r[0] + r[1] + r[3] + r[4] + r[5] + r[6]) / p / 1000:4.0f}")
