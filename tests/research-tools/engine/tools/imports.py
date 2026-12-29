#!/usr/bin/env python3
"""imports.py REGEX: which DLL of the game imports something matching REGEX, and the places that use it (function names)"""
import sys, glob, os, re, struct, bisect
H = "."; sys.dont_write_bytecode = True; sys.path.insert(0, H + "/tools"); import gamedis
def uses(D, want):
    vs, va, rs, ro = D.sec[0]; T = D.d[ro:ro + vs]; st = sorted(D.names); out = []
    for i in range(1, len(T) - 5):
        t = struct.unpack_from("<I", T, i)[0] - D.base
        if t in want: k = bisect.bisect(st, va + i) - 1; out.append((va + i, st[k] if k >= 0 else 0, D.names[st[k]][:100] if k >= 0 else "?", D.imp[t]))
    return out
if __name__ == "__main__":
    files = sorted(glob.glob(H + "/test/*.dll") + glob.glob(H + "/test/rtplugins/*.dll") + glob.glob(H + "/test/commonplugins/*.dll") + glob.glob(H + "/test/*.exe"))
    for f in files:
        n = os.path.basename(f)
        try:
            if n.lower().endswith(".exe"): continue
            D = gamedis.Dll(n[:-4])
        except Exception as e: print(n, "??", repr(e)); continue
        w = {r for r, x in D.imp.items() if re.search(sys.argv[1], x)}
        if not w: continue
        print("==", n)
        for a in uses(D, w): print("  ", hex(a[0]), "in", hex(a[1]), a[2], "->", a[3])
