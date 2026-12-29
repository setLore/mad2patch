#!/usr/bin/env python3
"""fmlocks.py: every enter (0x867c0) / leave (0x867e0) / semaphore wait (0x87a70) / signal (0x87a90) / Sleep (0x86640) / thread end wait (0x63a00) in fmod.dll with the operand that was pushed before, by function"""
import sys, re, bisect
sys.path.insert(0, "./tools")
import gamedis
D = gamedis.Dll("fmod"); st = sorted(r for r in D.names if r < 0xb3000)
W = {0x867c0: "ENTER", 0x867e0: "leave", 0x87a70: "SWAIT", 0x87a90: "signal", 0x86640: "SLEEP", 0x63a00: "THREADEND", 0x63ae0: "wake", 0x638e0: "THREADSTART"}
import struct
vs, va, rs, ro = D.sec[0]; T = D.d[ro:ro + vs]
sites = {}
for i in range(len(T) - 5):
    if T[i] == 0xe8:
        to = va + i + 5 + struct.unpack_from("<i", T, i + 1)[0]
        if to in W: sites[va + i] = W[to]
fn = {}
for a in sites: fn.setdefault(st[bisect.bisect(st, a) - 1], []).append(a)
for f in sorted(fn):
    end = next((x for x in st if x > f), f + 0x400); L = []
    ls = list(D.dis(f, end - f)); reg = {}; out = []; last = []
    for l, n in ls:
        m = re.match(r"([0-9a-f]+): (.*)", l)
        if not m: continue
        a, t = int(m[1], 16) - D.base, m[2]
        q = re.match(r"mov (e\w\w),(.*)", t) or re.match(r"lea (e\w\w),(.*)", t)
        if q: reg[q[1]] = q[2].replace("DWORD PTR ", "")
        p = re.match(r"push (.*)", t)
        if p: last.append(reg.get(p[1], p[1]).replace("DWORD PTR ", "") + ("" if p[1] not in reg else "(" + p[1] + ")"))
        if a in sites: out.append(f"{a:x} {sites[a]} {last[-1] if last else '?'}"); last = []
    print(f"{f:x} {D.names[f][:60]}"); [print("    ", o) for o in out]
