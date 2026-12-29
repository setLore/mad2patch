#!/usr/bin/env python3
"""vt.py DLL RVA|NAMEPART [N]: the entries of a vtable (RVA of ??_7... or part of its name) with names"""
import sys, re, struct
sys.path.insert(0, "./tools")
import gamedis
D = gamedis.Dll(sys.argv[1]); a = sys.argv[2]; n = int(sys.argv[3], 0) if len(sys.argv) > 3 else 48
for r in ([int(a, 16)] if re.fullmatch("0x[0-9a-f]+", a) else [r for r, s in sorted(D.names.items()) if re.search(a, s) and s.startswith("??_7")]):
    print("vtable", hex(r), D.names.get(r, ""))
    for i in range(n):
        v, = struct.unpack_from("<I", D.d, D.off(r + 4 * i)); v -= D.base
        if not D.sec[0][1] <= v < D.sec[0][1] + D.sec[0][0]: break
        print("  +%02x" % (4 * i), hex(v), D.names.get(v, "?")[:110])
