#!/usr/bin/env python3
"""loops.py DLL FUNC_RVA [SIZE]: only the calls and backward jumps of one function (outline), with names. loops.py DLL all: every function with a backward jump over a call to Sleep/yield/sleep/WaitFor/SwitchToThread"""
import sys, re, subprocess, tempfile
sys.path.insert(0, "./tools")
import gamedis
D = gamedis.Dll(sys.argv[1])
def lines(r, n):
    for l, note in D.dis(r, n):
        m = re.match(r"([0-9a-f]+): (.*)", l)
        if m: yield int(m[1], 16) - D.base, m[2], note
if sys.argv[2] != "all":
    r = int(sys.argv[2], 16); n = int(sys.argv[3], 0) if len(sys.argv) > 3 else D.size.get(r) or 0x200
    for a, t, note in lines(r, n):
        j = re.match(r"(j\w+|call|loop\w*) (.*)", t)
        if not j: continue
        k = re.match(r"0x([0-9a-f]+)", j[2]); to = int(k[1], 16) - D.base if k else None
        if j[1] == "call" or (to is not None and to < a): print(hex(a), t.replace(hex(D.base + (to or 0)), hex(to or 0)) if to is not None else t, " ; " + note if note else "", "  <== BACK" if j[1] != "call" else "")
