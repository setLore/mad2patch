#!/usr/bin/env python3
"""sprlog.py A B [N]: what the sprites with figures in them did, step by step (MAD2SPR=from:to, logs/NAME.bin.spr), first differences between two runs"""
import struct, sys
def read(n):
    d = open(f"logs/{n}.bin.spr", "rb").read(); r = {}
    ids, act = {}, {}
    for i in range(0, len(d) - 51, 52):
        v = struct.unpack_from("<8I2ffII", d, i); k = ids.setdefault(v[1], len(ids)); a = [act.setdefault((k, x), len(act)) if x else None for x in v[5:7]]
        r[v[0], k] = dict(unseen=v[2], before=f"{v[3]:06x}", after=f"{v[4]:02x}", new=v[5] != v[6], n=v[7], left0=round(v[8], 4), left=round(v[9], 4), dt=round(v[10], 5))
    return r, len(ids)
a, na = read(sys.argv[1]); b, nb = read(sys.argv[2]); N = int(sys.argv[3]) if len(sys.argv) > 3 else 12; print(f"{na} and {nb} sprites"); n = 0
for k in sorted(a):
    if k in b and any(a[k][x] != b[k][x] for x in ("new", "n", "left", "dt")):
        print(k, "\n   ", a[k], "\n   ", b[k]); n += 1
        if n >= N: break
