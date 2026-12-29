#!/usr/bin/env python3
"""bytes.py LOG ...: every big read of NAME.bin.big (MAD2BIG=2) against the archive, unpacked by zlib (tools/iga.py)"""
import sys, zlib, os; sys.path.insert(0, "./tools"); from iga import Iga
W = "./game-original/Content/Streams/win/"; names = {f.lower(): f for f in os.listdir(W)}; seen = {}
for l in open(0) if len(sys.argv) < 2 else (l for f in sys.argv[1:] for l in open(f)):
    a = l.split(); f = names[a[-8].replace("\\", "/").split("/")[-1].lower()]; seen.setdefault(f, {}).setdefault(int(a[-7], 16), set()).add((int(a[-6], 16), int(a[-5], 16), int(a[-4], 16), int(a[-3], 16)))
n = bad = left = mb = 0
for f, d in seen.items():
    A = Iga(W + f)
    for base, r in d.items():
        i = next(i for i in range(A.n) if A.d[i][0] == base); b = A.read(i)
        for at, size, crc, ok in r:
            if not ok: left += 1; continue
            n += 1; mb += size / 1e6
            if zlib.crc32(b[at:at + size]) != crc: bad += 1; print("DIFFERENT", f, A.names[i], hex(at), hex(size))
print(len(seen), "archives,", n, "reads,", round(mb), "MB, different:", bad, "left to the game:", left)
