#!/usr/bin/env python3
"""hookable.py: do all versions of the game have the functions this change hooks, with the first bytes hook() wants?"""
import struct
H = "./"
def exports(path):
    d = open(path, 'rb').read(); pe = struct.unpack_from('<I', d, 60)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]; o = struct.unpack_from('<H', d, pe + 20)[0]; S = [struct.unpack_from('<8sIIII', d, pe + 24 + o + 40 * i) for i in range(n)]
    off = lambda r: next((r - s[2] + s[4] for s in S if s[2] <= r < s[2] + max(s[1], s[3])), None)
    e = off(struct.unpack_from('<I', d, pe + 24 + 96)[0]); nn = struct.unpack_from('<I', d, e + 24)[0]; f, na, od = struct.unpack_from('<III', d, e + 28); r = {}
    for i in range(nn):
        a = off(struct.unpack_from('<I', d, off(na) + 4 * i)[0]); s = d[a:d.index(b'\0', a)].decode(); k = struct.unpack_from('<H', d, off(od) + 2 * i)[0]; r[s] = off(struct.unpack_from('<I', d, off(f) + 4 * k)[0])
    return d, r
for dll, name, l, want in (("igCore.dll", "?setString@igInternalStringPool@Core@Gap@@QAEPBDPBD@Z", 26, "8b54240433c0"), ("igGfx.dll", "?copyD3DSurfaces@igDxVisualContext@Gfx@Gap@@IAE_NPAUIDirect3DSurface9@@0HHHHHH@Z", 16, "83ec608b442464")):
    for v in ("game-original", "test-hook", "other-versions/mad2CZECH", "other-versions/mad2POLISH", "other-versions/mad2RUSSIAN"):
        d, r = exports(f"{H}{v}/{dll}"); at = r.get(name); b = d[at:at + l].hex() if at else "not exported"; print(dll, f"{v:28}", b, "ok" if b.startswith(want) else "NOT HOOKABLE")
