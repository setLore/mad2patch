#!/usr/bin/env python3
"""exedis.py FROM TO: Mad2.exe with the names of imported functions and variables"""
import os, re, subprocess, sys
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); F = H + "/game-original/Mad2.exe"; a, b = sys.argv[1:3]
imp = {}; lib = ""
for l in subprocess.run(["objdump", "-p", F], capture_output=True, text=True).stdout.splitlines():
    m = re.match(r"\s+DLL Name: (\S+)", l); lib = m.group(1) if m else lib; m = re.match(r"\s+0000([0-9a-f]{4})\s+\S+\s+[0-9a-f]+\s+(\S+)", l)
    if m: imp["0x40" + m.group(1)] = f"{lib[:-4]}!{m.group(2)}"
for l in subprocess.run(["objdump", "-d", "-M", "intel", "--no-show-raw-insn", "--start-address=" + a, "--stop-address=" + b, F], capture_output=True, text=True).stdout.splitlines()[7:]:
    m = re.search(r"ds:(0x40[0-9a-f]{4})", l); print(l.strip().replace("\t", " ") + ("  ; " + imp[m.group(1)][:110] if m and m.group(1) in imp else ""))
