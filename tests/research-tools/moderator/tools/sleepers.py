#!/usr/bin/env python3
"""sleepers.py: every call of Sleep / igThread::sleep in the game's own modules with the instructions just before it (how long?), without the C runtime's"""
import glob, os, re, struct, subprocess, sys
G = "./game-original/"
for f in sorted(glob.glob(G + "*.dll") + glob.glob(G + "rtplugins/*.dll") + [G + "Mad2.exe"]):
    if re.search("fmod|binkw32|havok", f, re.I): continue
    d = open(f, "rb").read(); pe = struct.unpack_from("<I", d, 0x3c)[0]; n = struct.unpack_from("<H", d, pe + 6)[0]; o = struct.unpack_from("<H", d, pe + 20)[0]; base = struct.unpack_from("<I", d, pe + 24 + 28)[0]; imp = struct.unpack_from("<I", d, pe + 24 + 104)[0]
    S = [struct.unpack_from("<IIII", d, pe + 24 + o + 40 * i + 8) for i in range(n)]
    def off(r):
        for vs, va, rs, ro in S:
            if va <= r < va + max(vs, rs): return r - va + ro
    want = {}; p = off(imp)
    while struct.unpack_from("<I", d, p + 12)[0]:
        ilt, _, _, name, iat = struct.unpack_from("<5I", d, p); p += 20; q = off(ilt or iat); k = 0
        while True:
            v = struct.unpack_from("<I", d, q + 4 * k)[0]
            if not v: break
            if not v >> 31:
                s = d[off(v) + 2:].split(b"\0", 1)[0].decode()
                if s in ("Sleep", "?sleep@igThread@Core@Gap@@SA?AVigResult@3@M@Z"): want[base + iat + 4 * k] = "Sleep" if s == "Sleep" else "igThread::sleep"
            k += 1
    for a, s in want.items():
        for m in re.finditer(re.escape(b"\xff\x15" + struct.pack("<I", a)) + b"|" + re.escape(b"\x8b") + b"[\x1d\x2d\x35\x3d]" + re.escape(struct.pack("<I", a)) + b"|" + re.escape(b"\xa1" + struct.pack("<I", a)), d):
            sec = next((x for x in S if x[3] <= m.start() < x[3] + x[2]), None)
            if not sec: continue
            va = base + m.start() - sec[3] + sec[1]
            t = subprocess.run(["objdump", "-d", "-M", "intel", f"--start-address={va - 24}", f"--stop-address={va + 12}", f], capture_output=True, text=True).stdout.split("\n")
            L = [re.sub(r"\s+", " ", x.split("\t", 2)[-1]) for x in t if re.match(r"\s*[0-9a-f]+:\t", x)]
            print(f"{os.path.basename(f)} +0x{va - base:x} {s}: " + " | ".join(L[-7:]))
