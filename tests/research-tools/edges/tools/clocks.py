#!/usr/bin/env python3
"""clocks.py: every place in the game's files that asks a clock of Windows (imports GetTickCount, timeGetTime, QueryPerformanceCounter)"""
import glob, os, struct
W = {b"GetTickCount", b"timeGetTime", b"QueryPerformanceCounter", b"GetTickCount64", b"timeGetSystemTime"}
for p in sorted(set(glob.glob("./game-original/**/*.dll", recursive=True) + glob.glob("./game-original/*.exe"))):
    b = open(p, "rb").read()
    try:
        pe = struct.unpack_from("<I", b, 60)[0]; n = struct.unpack_from("<H", b, pe + 6)[0]; o = struct.unpack_from("<H", b, pe + 20)[0]; base = struct.unpack_from("<I", b, pe + 24 + 28)[0]; S = [struct.unpack_from("<IIII", b, pe + 24 + o + 40 * i + 8) for i in range(n)]
        off = lambda r: next((r - v + q for s, v, z, q in S if v <= r < v + max(s, z)), None); rva = lambda x: next((x - q + v for s, v, z, q in S if q <= x < q + z), None)
        i = off(struct.unpack_from("<I", b, pe + 24 + 96 + 8)[0]); out = []
        while i and struct.unpack_from("<I", b, i + 12)[0]:
            olt, _, _, nm, ft = struct.unpack_from("<IIIII", b, i); k = 0; t = off(olt or ft)
            while struct.unpack_from("<I", b, t + 4 * k)[0]:
                v = struct.unpack_from("<I", b, t + 4 * k)[0]
                if not v >> 31:
                    a = off(v) + 2; f = b[a:a + 40].split(b"\0")[0]
                    if f in W:
                        slot = struct.pack("<I", base + ft + 4 * k); at = []; x = b.find(slot)
                        while x >= 0:
                            if b[x - 2:x] in (b"\xff\x15", b"\xff\x25", b"\x8b\x3d", b"\x8b\x35", b"\x8b\x1d", b"\x8b\x2d", b"\x8b\x0d", b"\x8b\x15") or b[x - 1:x] == b"\xa1": at.append(hex(rva(x - 2) or 0))
                            x = b.find(slot, x + 1)
                        out.append(f.decode() + " " + str(len(at)) + (" " + ",".join(at[:4]) if len(at) else ""))
                k += 1
            i += 20
        print(os.path.basename(p), "|", " ; ".join(out))
    except Exception as e: print(os.path.basename(p), "?", str(e)[:40])
