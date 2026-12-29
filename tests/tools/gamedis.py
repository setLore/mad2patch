#!/usr/bin/env python3
"""Disassembly of the game's DLLs with names: dis.py DLL RVA [LENGTH]  |  dis.py DLL name PART (search names)  |  dis.py DLL xref RVA|IMPORTPART"""
import csv, glob, os, re, struct, subprocess, sys, tempfile
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
class Dll:
    def __init__(s, name):
        s.path = next(f for f in glob.glob(H + "/test/**/*.dll", recursive=True) if os.path.basename(f).lower() == name.lower() + ".dll")
        d = s.d = open(s.path, "rb").read(); e, = struct.unpack_from("<I", d, 60); n, = struct.unpack_from("<H", d, e + 6); o, = struct.unpack_from("<H", d, e + 20)
        s.base, = struct.unpack_from("<I", d, e + 52); s.sec = [struct.unpack_from("<IIII", d, q + 8) for q in range(e + 24 + o, e + 24 + o + 40 * n, 40)]
        s.names, s.size, s.imp = {}, {}, {}
        for f in glob.glob(f"{H}/reference/recomp/source/maps/*/{name}/function_map.csv") + glob.glob(f"{H}/reference/recomp/source/maps/retail-fixed/{name}.csv"):
            rows = [r for r in csv.reader(open(f)) if re.fullmatch("[0-9a-f]{8}", r[0])]
            b = min(int(r[0], 16) for r in rows) & ~0xfff; b -= 0x1000
            for r in rows: s.names[int(r[0], 16) - b] = r[1]; s.size[int(r[0], 16) - b] = int(r[2])
        x = s.off(struct.unpack_from("<I", d, e + 24 + 96)[0]); nf, nn, af, an, ao = struct.unpack_from("<IIIII", d, x + 20)
        for i in range(nn):
            r, = struct.unpack_from("<I", d, s.off(af) + 4 * struct.unpack_from("<H", d, s.off(ao) + 2 * i)[0]); s.names[r] = s.cs(s.off(struct.unpack_from("<I", d, s.off(an) + 4 * i)[0]))
        p = s.off(struct.unpack_from("<I", d, e + 24 + 104)[0])
        while True:
            a, _, _, nm, ft = struct.unpack_from("<IIIII", d, p); p += 20
            if not nm: break
            i = 0
            while v := struct.unpack_from("<I", d, s.off(a or ft) + 4 * i)[0]:
                s.imp[ft + 4 * i] = s.cs(s.off(nm))[:-4] + "!" + (f"#{v & 0xffff}" if v >> 31 else s.cs(s.off(v) + 2)); i += 1
    def off(s, r): return next((r - va + ro for vs, va, rs, ro in s.sec if va <= r < va + rs), None)
    def cs(s, p): return s.d[p:s.d.index(b"\0", p)].decode(errors="replace")
    def dis(s, rva, n):
        with tempfile.NamedTemporaryFile() as t:
            t.write(s.d[s.off(rva):s.off(rva) + n]); t.flush()
            out = subprocess.run(["objdump", "-D", "-b", "binary", "-m", "i386", "-M", "intel", "--no-show-raw-insn", f"--adjust-vma={s.base + rva}", t.name], capture_output=True, text=True).stdout
        for l in out.splitlines()[7:]:
            note = ""
            for m in re.finditer(r"0x([0-9a-f]{6,8})", l.split("\t", 1)[-1]):
                r = int(m[1], 16) - s.base
                if r in s.imp: note = s.imp[r]
                elif r in s.names: note = s.names[r]
                elif "ds:" in l and s.off(r) and re.search(r"\bf\w+ ", l): note = "%g" % struct.unpack_from("<d" if "QWORD" in l else "<f", s.d, s.off(r))[0]
            yield re.sub(r"\s+", " ", l.strip().replace(f"{s.base >> 12:x}", "", 0)), note[:120]
if __name__ == "__main__":
    D = Dll(sys.argv[1])
    if sys.argv[2] == "name":
        for r, n in sorted(D.names.items()):
            if re.search(sys.argv[3], n, re.I): print(hex(r), D.size.get(r, ""), n[:150])
    elif sys.argv[2] == "xref":
        want = {int(sys.argv[3], 16)} if re.fullmatch("0x[0-9a-f]+", sys.argv[3]) else {r for r, n in D.imp.items() if re.search(sys.argv[3], n)}
        vs, va, rs, ro = D.sec[0]; T = D.d[ro:ro + vs]; st = sorted(D.names)
        import bisect
        for i in range(len(T) - 5):
            t = struct.unpack_from("<I", T, i)[0] - D.base; rel = va + i + 4 + struct.unpack_from("<i", T, i)[0] if T[i - 1] in (0xe8, 0xe9) else None
            if t in want or rel in want:
                k = bisect.bisect(st, va + i) - 1; print(hex(va + i), "in", hex(st[k]), D.names[st[k]][:110], "->", (D.imp.get(t) or hex(t if t in want else rel))[:90])
    else:
        r = int(sys.argv[2], 16)
        for l, n in D.dis(r, int(sys.argv[3], 0) if len(sys.argv) > 3 else D.size.get(r) or 0x100): print(l, (" ; " + n) if n else "")
