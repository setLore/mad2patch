#!/usr/bin/env python3
"""find_places.py: where the places used by mad2patch.c are in each version (game-original and other-versions/*)"""
import glob, os, re, struct
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
class PE:
    def __init__(s, p):
        d = s.d = open(p, "rb").read(); e, = struct.unpack_from("<I", d, 60); n, = struct.unpack_from("<H", d, e + 6); o, = struct.unpack_from("<H", d, e + 20); s.base, = struct.unpack_from("<I", d, e + 52)
        s.sec = [(d[q:q + 8].rstrip(b"\0").decode(),) + struct.unpack_from("<IIII", d, q + 8) for q in range(e + 24 + o, e + 24 + o + 40 * n, 40)]
        size = max(va + max(vs, rs) for _, vs, va, rs, ro in s.sec); s.m = bytearray(size)
        for _, vs, va, rs, ro in s.sec: s.m[va:va + min(vs, rs)] = d[ro:ro + min(vs, rs)]
        x, = struct.unpack_from("<I", d, e + 120); s.exp = {}
        if x:
            nn, = struct.unpack_from("<I", s.m, x + 24); f, na, od = struct.unpack_from("<III", s.m, x + 28)
            for i in range(nn):
                a, = struct.unpack_from("<I", s.m, na + 4 * i); k, = struct.unpack_from("<H", s.m, od + 2 * i); s.exp[s.m[a:s.m.index(0, a)].decode()] = struct.unpack_from("<I", s.m, f + 4 * k)[0]
    def u(s, a): return struct.unpack_from("<I", s.m, a)[0]
    def text(s): return next((va, va + vs) for n, vs, va, rs, ro in s.sec if n == ".text")
    def find(s, rx): lo, hi = s.text(); return [m.start() + lo for m in re.finditer(rx, bytes(s.m[lo:hi]), re.S)]
if __name__ == "__main__":
    for v in ["game-original"] + sorted(glob.glob("other-versions/*", root_dir=H)):
        print("==", v); V = PE(f"{H}/{v}/ViewerCommonLib.dll"); A = PE(f"{H}/{v}/ActorInfoLib.dll")
        for n, a in V.exp.items():
            if "flushSprite" in n: print("flushSprite", hex(a), V.m[a:a + 12].hex(), n); f = a
        lo, hi = V.text(); print("  calls to it:", [hex(i) for i in range(lo, hi - 5) if V.m[i] == 0xe8 and (i + 5 + struct.unpack_from("<i", V.m, i + 1)[0]) == f], "string", hex(V.u(f + 5) - V.base))
        print("fade  fld [x] fucompp:", [(hex(i), hex(V.u(i + 2) - V.base)) for i in V.find(rb"\xd9\x05....\xd9\xc1\xda\xe9\xdf\xe0\xf6\xc4\x44")], "0xcae3:", V.m[0xcae3:0xcae3 + 14].hex())
        ex = {a: n for n, a in A.exp.items()}; print("ActorInfoLib 0x1a030 exported as", ex.get(0x1a030)); print("  data exports:", [(hex(a), n) for a, n in sorted(ex.items()) if a >= 0x19000][:40])
