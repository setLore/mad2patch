#!/usr/bin/env python3
"""calls.py DLL RVA [LEN]: only calls, jumps, tests of the function (names shortened)"""
import sys,re,subprocess
H="."
o=subprocess.run([sys.executable,H+"/tools/gamedis.py",sys.argv[1],*sys.argv[2:4]],capture_output=True,text=True).stdout.split("\n")
def nice(n):
    n=n.strip(); d=""
    if "!" in n: d,n=n.split("!",1); d+="!"
    m=re.match(r"\?\??([^@]*)@([^@]*)@",n)
    return d+(f"{m[2]}::{m[1]}" if m else n)
for l in o:
    m=re.match(r"\s*([0-9a-f]+): (\S+)\s*(.*)$",l)
    if not m: continue
    a,op,r=m.groups()
    if op=="call" or op.startswith("j") or op in("ret","cmp","test","fcomp","fcom") or "?" in r:
        r,_,c=r.partition(";"); print(f"{int(a,16)&0xffffff:x} {op} {r.strip()[:60]} {nice(c)[:90]}")
