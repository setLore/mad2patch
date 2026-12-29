#!/usr/bin/env python3
"""versions.py: compares the program files of other-versions/* with game-original: same file, or which sections differ and by how much (date and checksum in the header do not count)"""
import glob, hashlib, os, struct, sys, time
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def pe(p):
    d = open(p, "rb").read(); e, = struct.unpack_from("<I", d, 60); n, = struct.unpack_from("<H", d, e + 6); o, = struct.unpack_from("<H", d, e + 20); t, = struct.unpack_from("<I", d, e + 8)
    s = {}
    for q in range(e + 24 + o, e + 24 + o + 40 * n, 40): vs, va, rs, ro = struct.unpack_from("<IIII", d, q + 8); s[d[q:q + 8].rstrip(b"\0").decode()] = (va, d[ro:ro + min(rs, vs)] if vs else b"")
    return time.strftime("%Y-%m-%d", time.gmtime(t)), s, hashlib.sha256(d).hexdigest()[:12], len(d)
V = sys.argv[1:] or ["game-original"] + sorted(glob.glob("other-versions/*", root_dir=H))
F = sorted({os.path.relpath(f, f"{H}/{v}") for v in V for g in ("*.dll", "*.exe", "rtplugins/*.dll", "commonplugins/*.dll") for f in glob.glob(f"{H}/{v}/{g}")})
for f in F:
    a = pe(f"{H}/{V[0]}/{f}") if os.path.exists(f"{H}/{V[0]}/{f}") else None; out = []; seen = {}
    for v in V[1:]:
        p = f"{H}/{v}/{f}"; name = v.split("/")[-1].replace("mad2", "")
        if not os.path.exists(p): out.append(name + ": missing"); continue
        b = pe(p); key = b[2]
        if key in seen: out.append(f"{name}: = {seen[key]}"); continue
        seen[key] = name
        if not a: out.append(f"{name}: only there"); continue
        if b[2] == a[2]: out.append(name + ": same"); continue
        diff = [k for k in a[1] if k not in b[1] or a[1][k] != b[1][k]]
        out.append(f"{name}: {b[0]}, " + ("; ".join(f"{k} {len(a[1][k][1])}->{len(b[1].get(k, (0, b''))[1])}" + (f" ({sum(x != y for x, y in zip(a[1][k][1], b[1][k][1]))} bytes differ)" if k in b[1] and len(a[1][k][1]) == len(b[1][k][1]) else "") for k in diff) or "sections the same, only the header"))
    print(f"{f:38s} {a[0] if a else '-'} | " + " | ".join(out))
