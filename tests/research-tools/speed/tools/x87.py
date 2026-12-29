#!/usr/bin/env python3
"""x87.py DLL FROM TO [NAME=ADDR ...]: runs a straight piece of x87 code with names instead of numbers and says what ends up in memory. f(..) = rounded to float when stored. Input words are named by their place ([esi+4] -> esi_4)."""
import re, sys; sys.path.insert(0, "./tools"); sys.dont_write_bytecode = True; import gamedis
def run(dll, a, b, show=None, esp0=0):
    D = gamedis.Dll(dll); st = []; mem = {}; regs = {}; out = []; sp = esp0
    def key(m):
        r, s = re.fullmatch(r"(e\w\w)?(?:\+?(0x[0-9a-f]+))?(?:-(0x[0-9a-f]+))?", m).groups()[:2]; o = int(s, 16) if s else 0; m2 = re.search(r"-(0x[0-9a-f]+)$", m); o -= int(m2[1], 16) if m2 else 0
        return (r, o + (sp if r == "esp" else 0))
    def load(m, q): k = key(m); return mem.get(k, f"{k[0]}{'d' if q else ''}_{k[1]:x}")
    for l, n in D.dis(a, b - a):
        ins = l.split(": ", 1)[1].strip(); op, _, arg = ins.partition(" "); m = re.search(r"(DWORD|QWORD) PTR (?:ds:)?\[([^\]]+)\]", arg); q = bool(m and m[1] == "QWORD"); ref = m and m[2]
        idx = [int(x) for x in re.findall(r"st\((\d)\)", arg)]
        if op == "push": sp -= 4
        elif op == "pop": sp += 4
        elif op in ("sub", "add") and arg.startswith("esp,"): sp += (1 if op == "add" else -1) * int(arg.split(",")[1], 16)
        elif op == "fld": st.insert(0, load(ref, q) if ref else st[idx[0] if idx else 0])
        elif op == "fldz": st.insert(0, "0")
        elif op == "fld1": st.insert(0, "1")
        elif op in ("fst", "fstp"):
            v = st[0]
            if ref: mem[key(ref)] = v if q else (v if re.fullmatch(r"f\(.*\)|\w+", v) and v.count("(") <= 1 else f"f({v})"); out.append((key(ref), mem[key(ref)]))
            elif idx: st[idx[0]] = v
            if op == "fstp": st.pop(0)
        elif op == "fxch": i = idx[0] if idx else 1; st[0], st[i] = st[i], st[0]
        elif op == "fchs": st[0] = f"-{st[0]}"
        elif op == "fabs": st[0] = f"|{st[0]}|"
        elif re.fullmatch(r"f(add|mul|sub|subr|div|divr)p?", op):
            k = re.fullmatch(r"f(add|mul|sub|subr|div|divr)(p?)", op); o = k[1]; pop = k[2]; f = {"add": "({}+{})", "mul": "{}*{}", "sub": "({}-{})", "subr": "({1}-{0})", "div": "({}/{})", "divr": "({1}/{0})"}[o]
            if ref: st[0] = f.format(st[0], load(ref, q))
            else:
                t = re.findall(r"st(?:\((\d)\))?", arg); d = int(t[0] or 0) if t else 1; s_ = int(t[1] or 0) if len(t) > 1 else 0; st[d] = f.format(st[d], st[s_])
                if pop: st.pop(0)
        elif op.startswith("f"): out.append(("?", ins))
        elif op in ("movaps", "movups") and "XMMWORD" in arg:
            w = re.search(r"\[([^\]]+)\]", arg)[1]; k = key(w)
            if arg.startswith("xmm"): regs[arg.split(",")[0]] = [mem.get((k[0], k[1] + 4 * i)) for i in range(4)]
            else:
                for i, v in enumerate(regs.get(arg.split(",")[1], [])): mem[(k[0], k[1] + 4 * i)] = v
        elif op == "mov" and ref and not arg.startswith("DWORD"): regs[arg.split(",")[0]] = mem.get(key(ref), f"{key(ref)}")
        elif op == "call": out.append(("call", n, sp))
    return mem, st, out, sp
if __name__ == "__main__":
    mem, st, out, sp = run(sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)); ren = dict(x.split("=") for x in sys.argv[4:] if "=" in x)
    for k, v in sorted(mem.items(), key=lambda x: (str(x[0][0]), x[0][1])):
        for a, b in ren.items(): v = v and re.sub(rf"\b{a}\b", b, v)
        print(k[0], hex(k[1]), "=", v)
    print("stack", st, "esp", hex(sp))
