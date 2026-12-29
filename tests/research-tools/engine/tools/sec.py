#!/usr/bin/env python3
"""sec.py FILE.bin.sec [FROM TO]: the test build's lines (18 numbers each) as text: ms, then per second: steps, pictures, calls without a step, long steps, game time"""
import struct, sys
b = open(sys.argv[1], "rb").read(); R = [struct.unpack("<18i", b[i:i + 72]) for i in range(0, len(b) - 71, 72)]; a, c = (float(x) for x in sys.argv[2:4]) if len(sys.argv) > 3 else (0, 1e9)
print("\n".join(" ".join(f"{x:7}" for x in r[:8]) for r in R if a <= r[0] / 1000 <= c))
