#!/usr/bin/env python3
"""iga.py ARCHIVE [PART [OUTDIR]]: lists the files of a .bld/.arc archive of the game (IGA version 2), or writes those with PART in their name to OUTDIR"""
import os, struct, sys, zlib
class Iga:
    def __init__(s, path):
        s.f = open(path, "rb"); h = s.f.read(48); s.e = "<" if h[:4] == b"\x1a\x41\x47\x49"[::-1] or struct.unpack("<I", h[:4])[0] == 0x1A414749 else ">"
        _, _, _, n, _, _, nt, ns, *s.rows = struct.unpack(s.e + "12I", h); s.n = n; t = s.f.read(16 * n); s.d = [struct.unpack_from(s.e + "III", t, 4 * n + 12 * i) for i in range(n)]
        s.f.seek(nt); b = s.f.read(ns); s.names = [b[o:b.index(b"\0", o)].decode("latin1") for o in struct.unpack_from(f"{s.e}{n}I", b)]
    def read(s, i):
        at, size, mode = s.d[i]
        if mode == 0xffffffff: s.f.seek(at); return s.f.read(size)
        sec = (size + 0x7ff) // 0x800; t = 2 if sec < 0x80 else 1 if sec < 0x8000 else 0; w = (4, 2, 1)[t]; c = max(1, (size + 0x7fff) // 0x8000)
        base = 0x30 + 16 * s.n + (0, 4 * s.rows[0], 4 * s.rows[0] + 2 * s.rows[1])[t]; s.f.seek(base + mode * w); r = s.f.read(c * w); out = []
        for j in range(c):
            if t == 0: lo, hi = struct.unpack_from(s.e + "HH", r, 4 * j); o, z = lo | (hi & 0x7fff) << 16, hi >> 15
            elif t == 1: v, = struct.unpack_from(s.e + "H", r, 2 * j); o, z = v & 0x7fff, v >> 15
            else: o, z = r[j] & 0x7f, r[j] >> 7
            want = min(size - 0x8000 * j, 0x8000); s.f.seek(at + o * 0x800)
            out.append(zlib.decompressobj().decompress(s.f.read(struct.unpack(">H", s.f.read(2))[0]))[:want] if z else s.f.read(want))
        return b"".join(out)
if __name__ == "__main__":
    a = Iga(sys.argv[1])
    for i, n in enumerate(a.names):
        if len(sys.argv) > 2 and sys.argv[2].lower() not in n.lower(): continue
        print(f"{a.d[i][1]:10} {n}")
        if len(sys.argv) > 3: os.makedirs(sys.argv[3], exist_ok=True); open(os.path.join(sys.argv[3], n.replace("\\", "/").split("/")[-1]), "wb").write(a.read(i))
