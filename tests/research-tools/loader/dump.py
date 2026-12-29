#!/usr/bin/env python3
"""dump.py DLL ...: the whole .text of a DLL with names, one block per function, into swarm/loader/dis/DLL.txt (RVA addresses)"""
import re, struct, subprocess, sys, tempfile, bisect
sys.path.insert(0, "./tools"); sys.dont_write_bytecode = True
from gamedis import Dll
def dem(n):      # short readable name
    m = re.match(r"\?\??([\w?$@]+?)@Gap@@", n)
    if n.startswith("?") and m:
        p = m[1].split("@"); p = [x for x in p if x and x not in ("Core",)]
        if n.startswith("??0"): return p[0][1:] + "::ctor"
        if n.startswith("??1"): return p[0][1:] + "::dtor"
        if len(p) > 1 and not p[0].startswith("$") and not p[0].startswith("?$"): return "::".join(reversed(p[:3])) if len(p) < 5 else "::".join(reversed(p))
    return n
for name in sys.argv[1:]:
    D = Dll(name); vs, va, rs, ro = D.sec[0]; out = open(f"./swarm/loader/dis/{name}.txt", "w")
    with tempfile.NamedTemporaryFile(dir="./swarm/loader/dis") as t:
        t.write(D.d[ro:ro + min(vs, rs)]); t.flush()
        txt = subprocess.run(["objdump", "-D", "-b", "binary", "-m", "i386", "-M", "intel", "--no-show-raw-insn", f"--adjust-vma={D.base + va}", t.name], capture_output=True, text=True).stdout
    for l in txt.splitlines()[7:]:
        m = re.match(r"\s*([0-9a-f]+):\s*(.*)", l)
        if not m: continue
        r = int(m[1], 16) - D.base; ins = re.sub(r"\s+", " ", m[2])
        if r in D.names: out.write(f"\n===== {r:#x} {dem(D.names[r])}   [{D.names[r][:150]}]\n")
        notes = []
        for k in re.finditer(r"0x([0-9a-f]{6,8})", ins):
            a = int(k[1], 16) - D.base
            if a in D.imp: notes.append(dem(D.imp[a].split("!", 1)[1]) if "?" in D.imp[a] else D.imp[a])
            elif a in D.names: notes.append(dem(D.names[a]))
            elif 0 < a < 0x400000:
                o = D.off(a)
                if o and not va <= a < va + vs:
                    s = D.d[o:o + 60].split(b"\0")[0]
                    if len(s) > 3 and all(32 <= c < 127 for c in s): notes.append(repr(s.decode()))
                    elif re.search(r"\bf\w+ ", ins): notes.append("%g" % struct.unpack_from("<d" if "QWORD" in ins else "<f", D.d, o)[0])
        ins = re.sub(r"0x([0-9a-f]{6,8})", lambda k: hex(int(k[1], 16) - D.base) if 0 <= int(k[1], 16) - D.base < 0x400000 else k[0], ins)
        out.write(f"{r:x}: {ins}" + (" ; " + ", ".join(notes) if notes else "") + "\n")
    out.close(); print(name, "done")
