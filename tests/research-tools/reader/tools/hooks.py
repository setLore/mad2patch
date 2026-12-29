#!/usr/bin/env python3
"""For every hooked function: address, first instructions, returns, relative jumps into the moved bytes, direct callers in the same DLL and which
volatile registers those read after the call before writing them (link-time code generation may rely on what the callee leaves alone)."""
import sys, re, struct, bisect, os
sys.path.insert(0, "./tools")
import gamedis
GAME = os.environ.get("GAMEDIR")
HOOKS = [
 ("igInsight", "?handleEvents@igInsightCore@Insight@Gap@@QAEXXZ", 6), ("igInsight", "?drawFrame@igInsightCore@Insight@Gap@@QAEXXZ", 6),
 ("igSg", "?pushBlendMatrixPalette@igTraversal@Sg@Gap@@QAEXPAVigMatrix44f@Math@3@H@Z", 6), ("igCore", "?setString@igInternalStringPool@Core@Gap@@QAEPBDPBD@Z", 6),
 ("igGfx", "?copyD3DSurfaces@igDxVisualContext@Gfx@Gap@@IAE_NPAUIDirect3DSurface9@@0HHHHHH@Z", 7), ("igSg", 0x1a750, 6),
 ("igGfx", "?resetDevice@igDxVisualContext@Gfx@Gap@@QAE_NXZ", 8), ("igGfx", "?releaseVolatileResources@igDxVisualContext@Gfx@Gap@@IAEXXZ", 8),
 ("igGfx", "?setDeviceParameters@igDxDevice@Gfx@Gap@@QAE_NAAUigRenderDestinationFormat@23@@Z", 7), ("igGfx", "?endDraw@igDxVisualContext@Gfx@Gap@@UAEXXZ", 7),
 ("igGfx", "?updateMatrixPalette@igDxVisualContext@Gfx@Gap@@IAEX_N@Z", 6), ("igGfx", "?enumDisplayModes@igDxDevice@Gfx@Gap@@IAEXW4_D3DFORMAT@@@Z", 0),
 ("igDisplay", "?setRenderDestinationSize@igWin32Window@Display@Gap@@IAE_NXZ", 8), ("igDisplay", "?setVideoMode@igWin32Window@Display@Gap@@UAE_N_NHHH@Z", 8),
 ("igDisplay", "?dispatchEvent@igWin32Window@Display@Gap@@SGJPAUHWND__@@IIJ@Z", 10),
 ("igDisplay", "?getEvents@igWin32KeyboardMouseController@Display@Gap@@UAEXPAVigInterfaceManager@23@@Z", 6),
 ("ViewerCommonLib", "?commonTraverse@SpriteGeo@ViewerCommon@Gap@@SA?AW4IG_TRAVERSAL_RETURN@Sg@3@PAVigTraversal@53@PAVigObject@Core@3@@Z", 6),
 ("ViewerCommonLib", "?updateFromTransform@SpriteGeo@ViewerCommon@Gap@@QAEXM@Z", 6), ("ViewerCommonLib", "?flushSprite@SpriteGeo@ViewerCommon@Gap@@QAEXH@Z", 9),
 ("ActorRTLib", "?update@ActorRTInfoManager@TFBActor@Gap@@UAEXXZ", 5),
 ("fmod", 0x4e400, 6), ("fmod", 0x1ea00, 5), ("fmod", 0x61ca0, 5), ("fmod", 0x50420, 5), ("fmod", 0x863a0, 6), ("fmod", 0x5c1c0, 6)]
R = {}
for i, (r, x, l, h) in enumerate([("eax","ax","al","ah"),("ecx","cx","cl","ch"),("edx","dx","dl","dh")]):
    R[r] = (r, 15); R[x] = (r, 3); R[l] = (r, 1); R[h] = (r, 2)
for i in range(8): R[f"xmm{i}"] = (f"xmm{i}", 15)
WR = re.compile(r"^(mov(?!s[bwd]\b)\w*|lea|cvt\w+|pop|set\w+|sqrt[sp][sd]|rcp\w+|rsqrt\w+|pshuf\w+)$")
def regs(s): return [R[m] for m in re.findall(r"\b(eax|ax|al|ah|ecx|cx|cl|ch|edx|dx|dl|dh|xmm[0-7])\b", s)]
def rw(mn, ops):
    parts = [p.strip() for p in ops.split(",")] if ops else []
    rd, wr = [], []
    if not parts: 
        if mn in ("cdq",): return [("eax", 15)], [("edx", 15)]
        if mn in ("cwde",): return [("eax", 3)], [("eax", 15)]
        return rd, wr
    d = parts[0]; src = ",".join(parts[1:])
    isreg = d in R
    if mn in ("xor","xorps","xorpd","pxor","sub","subps") and len(parts) == 2 and parts[0] == parts[1] and isreg: return [], [R[d]]
    if mn in ("push","call","jmp"): return regs(ops), []
    if mn in ("idiv","div","mul"): return regs(ops) + [("eax",15)] + ([("edx",15)] if mn != "mul" else []), [("eax",15),("edx",15)]
    if mn == "imul" and len(parts) == 3: return regs(src), [R[d]] if isreg else []
    if mn in ("cmp","test","comiss","ucomiss","comisd","ucomisd"): return regs(ops), []
    if WR.match(mn):
        if isreg: return regs(src), [R[d]]
        return regs(ops), []
    if mn.startswith("rep") or mn.startswith("movs") : return [("ecx",15)], [("ecx",15)]
    if mn.startswith("f") or mn.startswith("j"): return regs(ops), []
    return regs(ops), [R[d]] if isreg else []
def live(D, start, lo, hi):
    """walks forward from start; returns {(reg, address, text)} read before written"""
    out, seen, todo = set(), set(), [(start, {r: 15 for r in ["eax","ecx","edx"] + [f"xmm{i}" for i in range(8)]}, 0)]
    code = {}
    prev = None
    for l, n in D.dis(lo, hi - lo):
        m = re.match(r"([0-9a-f]+): ?(\S+) ?(.*)$", l)
        if not m: continue
        a = int(m[1], 16) - D.base; code[a] = [m[2], m[3], None, n]
        if prev is not None: code[prev][2] = a
        prev = a
    while todo:
        a, st, steps = todo.pop(); st = dict(st)
        while a in code and steps < 400:
            key = (a, tuple(sorted(st.items())))
            if key in seen: break
            seen.add(key); mn, ops, nx, note = code[a]; steps += 1
            if mn in ("rep","repz","repnz","lock"): p = ops.split(" ", 1); mn = p[0]; ops = p[1] if len(p) > 1 else ""; 
            rd, wr = rw(mn, ops)
            if mn in ("stos","movs","scas","cmps","lods"): rd = [("ecx",15)] ; wr = [("ecx",15)]
            for r, b in rd:
                if st.get(r, 0) & b: out.add((r, hex(a), f"{mn} {ops}")); st[r] = 0
            for r, b in wr:
                if r in st: st[r] &= ~b
            if mn == "call":
                for r in ("ecx", "edx"):
                    if st.get(r): out.add((r + "?", hex(a), f"call {ops} ({note[:60]})"))
                break
            if mn.startswith("ret"):
                if st.get("eax"): out.add(("eax>ret", hex(a), "returned"))
                break
            st = {r: b for r, b in st.items() if b}
            if not st: break
            t = re.match(r"0x([0-9a-f]+)$", ops)
            if mn == "jmp":
                if not t: break
                a = int(t[1], 16) - D.base; continue
            if mn.startswith("j") and t: todo.append((int(t[1], 16) - D.base, st, steps))
            a = nx
    return out
if __name__ == "__main__":
    only = sys.argv[1:]; cache = {}
    for dll, name, n in HOOKS:
        if only and dll not in only: continue
        D = cache.setdefault(dll, None) or gamedis.Dll(dll); cache[dll] = D
        inv = {v: k for k, v in D.names.items()}
        f = name if isinstance(name, int) else inv.get(name)
        print(f"\n== {dll} {name if isinstance(name, str) else hex(name)} = {f and hex(f)} moved {n}")
        if f is None: continue
        st = sorted(D.names); k = bisect.bisect(st, f); end = st[k] if k < len(st) else f + 0x400
        end = max(end, f + 0x40)
        first = [l for l, _ in D.dis(f, 24) if re.match(r"[0-9a-f]+:", l)]
        ends = [int(l.split(":")[0], 16) - D.base - f for l in first]
        print("   first:", " | ".join(re.sub(r"^\w+: ", "", l) for l in first[:7]), " starts at", ends[:7], "ok" if not n or n in ends else "NOT WHOLE")
        rets = sorted({l.split(": ", 1)[1] for l, _ in D.dis(f, min(end - f, 0x3000)) if re.search(r": ret", l)}); print("   size to next name", hex(end - f), "returns:", rets)
        vs, va, rs, ro = D.sec[0]; T = D.d[ro:ro + min(vs, rs)]
        into, callers = [], []
        for i in range(len(T) - 6):
            b = T[i]
            if b in (0xe8, 0xe9): t = va + i + 5 + struct.unpack_from("<i", T, i + 1)[0]; 
            elif b == 0x0f and 0x80 <= T[i + 1] <= 0x8f: t = va + i + 6 + struct.unpack_from("<i", T, i + 2)[0]
            elif 0x70 <= b <= 0x7f or b in (0xeb, 0xe0, 0xe1, 0xe2, 0xe3): t = va + i + 2 + struct.unpack_from("<b", T, i + 1)[0]
            else: continue
            if f < t < f + max(n, 5): into.append((hex(va + i), hex(t)))
            if t == f and b in (0xe8, 0xe9): callers.append(va + i)
        print("   jumps into moved bytes:", into or "none", " direct callers:", len(callers))
        for c in callers:
            k = bisect.bisect(st, c) - 1; lo = st[k]; hi = st[k + 1] if k + 1 < len(st) else c + 0x400
            L = live(D, c + 5, lo if lo > c - 0x6000 else c, max(min(hi, c + 0x3000), c + 0x80))
            print("     from", hex(c), "in", D.names[st[k]][:70], "e9!" if T[c - va] == 0xe9 else "", "reads after:", sorted(L) or "nothing")
