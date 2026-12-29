#!/usr/bin/env python3
"""samples.py NAME [PHASE=draw] [TOP=30] [UNDER=part of a function name] [TREE=depth [FROM=1: beginning at UNDER]]: adds up logs/NAME.bin.samples (sample.h, MAD2SAMPLE="from:length[:every us]").
Every sample: eip and the return addresses on the stack. A return address counts only if the call before it goes to the function found last (or cannot be told: call through a register), so old values on the stack fall out.
Time in DLLs that are not the game's (d3d9 = DXVK, ntdll, msvcr80, the driver) counts for the game's function that called them. PHASE: step, draw, show, wait, else, all. UNDER: only samples with that function on the stack.
Prints: share of the phases; own time by function (code of the game itself); time in other DLLs by the game's call; time including everything called."""
import bisect, os, re, struct, sys; from collections import Counter, defaultdict
H = "."; sys.dont_write_bytecode = True; sys.path.insert(0, H + "/tools"); import gamedis
METH = "QueryInterface AddRef Release TestCooperativeLevel GetAvailableTextureMem EvictManagedResources GetDirect3D GetDeviceCaps GetDisplayMode GetCreationParameters SetCursorProperties SetCursorPosition ShowCursor CreateAdditionalSwapChain GetSwapChain GetNumberOfSwapChains Reset Present GetBackBuffer GetRasterStatus SetDialogBoxMode SetGammaRamp GetGammaRamp CreateTexture CreateVolumeTexture CreateCubeTexture CreateVertexBuffer CreateIndexBuffer CreateRenderTarget CreateDepthStencilSurface UpdateSurface UpdateTexture GetRenderTargetData GetFrontBufferData StretchRect ColorFill CreateOffscreenPlainSurface SetRenderTarget GetRenderTarget SetDepthStencilSurface GetDepthStencilSurface BeginScene EndScene Clear SetTransform GetTransform MultiplyTransform SetViewport GetViewport SetMaterial GetMaterial SetLight GetLight LightEnable GetLightEnable SetClipPlane GetClipPlane SetRenderState GetRenderState CreateStateBlock BeginStateBlock EndStateBlock SetClipStatus GetClipStatus GetTexture SetTexture GetTextureStageState SetTextureStageState GetSamplerState SetSamplerState ValidateDevice SetPaletteEntries GetPaletteEntries SetCurrentTexturePalette GetCurrentTexturePalette SetScissorRect GetScissorRect SetSoftwareVertexProcessing GetSoftwareVertexProcessing SetNPatchMode GetNPatchMode DrawPrimitive DrawIndexedPrimitive DrawPrimitiveUP DrawIndexedPrimitiveUP ProcessVertices CreateVertexDeclaration SetVertexDeclaration GetVertexDeclaration SetFVF GetFVF CreateVertexShader SetVertexShader GetVertexShader SetVertexShaderConstantF GetVertexShaderConstantF SetVertexShaderConstantI GetVertexShaderConstantI SetVertexShaderConstantB GetVertexShaderConstantB SetStreamSource GetStreamSource SetStreamSourceFreq GetStreamSourceFreq SetIndices GetIndices CreatePixelShader SetPixelShader GetPixelShader SetPixelShaderConstantF GetPixelShaderConstantF SetPixelShaderConstantI GetPixelShaderConstantI SetPixelShaderConstantB GetPixelShaderConstantB DrawRectPatch DrawTriPatch DeletePatch CreateQuery".split()
PH = ["else", "step", "draw", "show", "wait"]
GAME = {os.path.basename(f).lower()[:-4]: os.path.basename(f)[:-4] for d in ("/test-hook", "/test-hook/rtplugins", "/test-hook/commonplugins") if os.path.isdir(H + d) for f in os.listdir(H + d) if f.lower().endswith(".dll") and f.lower() not in ("mad2patch.dll", "binkw32.dll", "awl.dll")} | {"awl": "AWL"}
def nice(n):      # ?name@Class@Ns@@... -> Class::name
    m = re.match(r"\?\??([^@]*)@([^@]*)@", n)
    if n.startswith("??_G") or n.startswith("??_E") or n.startswith("??1"): return re.sub(r"^\?\?(_G|_E|1)", "~", n).split("@")[0]
    if n.startswith("??0"): return n[3:].split("@")[0] + "::ctor"
    return f"{m[2]}::{m[1]}" if m else n
class Mod:
    all = {}
    def __new__(c, name):
        if name.lower() in c.all: return c.all[name.lower()]
        s = super().__new__(c); c.all[name.lower()] = s; s.name = GAME[name.lower()]; s.d = D = gamedis.Dll(s.name); s.st = sorted(D.names); s.by = {n: r for r, n in D.names.items()}; s.cache = {}; return s
    def fn(s, r):
        i = bisect.bisect(s.st, r) - 1; return s.st[i] if i >= 0 else 0
    def at(s, r, n):
        o = s.d.off(r); return s.d.d[o:o + n] if o is not None else b""
    def imp(s, rva):      # an import -> the function in another of the game's DLLs, or its name
        n = s.d.imp.get(rva)
        if not n: return None
        dll, f = n.split("!", 1)
        if dll.lower() in GAME:
            m = Mod(dll); return m.follow(m.by[f]) if f in m.by else (dll, f)
        return n
    def follow(s, r, depth=0):      # jumps to jumps
        b = s.at(r, 6)
        if depth < 4 and b[:1] == b"\xe9": return s.follow(r + 5 + struct.unpack("<i", b[1:5])[0], depth + 1)
        if b[:2] == b"\xff\x25": return s.imp(struct.unpack("<I", b[2:])[0] - s.d.base) or (s.name.lower(), s.fn(r))
        return (s.name.lower(), s.fn(r))
    def target(s, r):      # of the call that ends at r: (module, function), a name, or ("?", place in a table or -1)
        if r in s.cache: return s.cache[r]
        b = s.at(r - 7, 7); t = ("?", -1)
        if len(b) == 7:
            if b[2] == 0xe8 and 0 < r + struct.unpack("<i", b[3:])[0] < s.st[-1] + 0x20000: t = s.follow(r + struct.unpack("<i", b[3:])[0])
            elif b[1] == 0xff and b[2] == 0x15: t = s.imp(struct.unpack("<I", b[3:])[0] - s.d.base) or ("?", -1)
            elif b[1] == 0xff and b[2] & 0xf8 == 0x90: t = ("?", struct.unpack("<I", b[3:])[0])
            elif b[4] == 0xff and b[5] & 0xf8 == 0x50: t = ("?", b[6])
        s.cache[r] = t; return t
    def tails(s):      # {function: functions of this DLL that end with a jump to it}
        if not hasattr(s, "tl"):
            s.tl = defaultdict(set); names = set(s.st); vs, va, rs, ro = s.d.sec[0]; T = s.d.d[ro:ro + rs]; i = T.find(b"\xe9")
            while i >= 0 and i + 5 <= len(T):
                t = va + i + 5 + struct.unpack_from("<i", T, i + 1)[0]
                if t in names and s.fn(va + i) != t: s.tl[t].add(s.fn(va + i))
                i = T.find(b"\xe9", i + 1)
        return s.tl
    def label(s, f): return f"{s.name}:{f:x} {nice(s.d.names.get(f, '?'))[:70]}"
def load(name):
    d = open(name if "/" in name else f"{H}/logs/{name}.bin.samples", "rb").read(); n, = struct.unpack_from("<I", d); mods = [None]; p = 4
    for i in range(n): b, sz, t, e = struct.unpack_from("<4I", d, p); mods.append(d[p + 16:p + 48].split(b"\0")[0].decode()); p += 48
    cw, = struct.unpack_from("<I", d, p); p += 4; load.cw = f"fpu {cw & 0xffff:x}/{cw >> 16:x}"; S = []; w = struct.unpack_from(f"<{(len(d) - p) // 4}I", d, p); i = 0
    while i + 6 < len(w):
        k = w[i + 5]
        if i + 6 + k > len(w): break
        S.append((w[i], w[i + 1], w[i + 2], w[i + 3], w[i + 4], [(mods[x >> 24], x & 0xffffff) if x else ("?", 0) for x in w[i + 6:i + 6 + k]])); i += 6 + k
    return mods, S
def chain(a):      # -> (outside: the first DLL that is not the game's or "", list of (module, function, return address) of the game from the inside out)
    def low(m): return m[:-4].lower() if m.lower().endswith(".dll") else m.lower()
    m, r = a[0]; m = low(m); out, ch, cur = "", [], None; names = []
    if m in GAME: M = Mod(m); cur = (m, M.fn(r)); ch.append((m, cur[1], r))
    else: out = m
    c = [(low(m), r) for m, r in a[1:]]; i = 0
    while i < len(c):
        m, r = c[i]
        if m == "mad2patch": cur = "any" if cur else None; i += 1; continue
        if cur in (None, "any"):
            if m not in GAME:
                if cur is None and m not in names: names.append(m)
                i += 1; continue
            t = Mod(m).target(r)
            if cur is None and isinstance(t, tuple) and t[0] != "?": i += 1; continue      # that call goes to the game itself: an old value
            j = i
        else:      # a call that certainly goes to the function found last, a little further up; else the nearest call through a register
            same = {cur} | {(cur[0], f) for f in Mod(cur[0]).tails().get(cur[1], ())}
            j = next((k for k in range(i, min(i + 34, len(c))) if c[k][0] in GAME and Mod(c[k][0]).target(c[k][1]) in same), None)
            if j is None: j = next((k for k in range(i, len(c)) if c[k][0] == "mad2patch" or (c[k][0] in GAME and isinstance(t := Mod(c[k][0]).target(c[k][1]), tuple) and t[0] == "?")), None)
            if j is None: break
            if c[j][0] == "mad2patch": i = j; continue
        m, r = c[j]; cur = (m, Mod(m).fn(r)); ch.append((m, cur[1], r)); i = j + 1
    return out, names, ch
if __name__ == "__main__":
    E = os.environ; mods, S = load(sys.argv[1]); ph = E.get("PHASE", "all"); top = int(E.get("TOP", 30)); under = E.get("UNDER"); T = S[-1][0] - S[0][0]; cnt = Counter(PH[x[1]] for x in S)
    pics = max(1, S[-1][2] - S[0][2]); steps = max(1, S[-1][3] - S[0][3]); us = T / len(S)
    SKIP = (lambda L: next((i for i, x in enumerate(L) if re.search(under, x)), 0)) if under and E.get("FROM") else (lambda L: 0)
    print(f"{load.cw} {len(S)} samples in {T / 1e6:.1f} s, {pics / T * 1e6:.0f} pictures/s ({T / pics:.0f} us each), {steps / T * 1e6:.0f} steps/s | stopped {sum(x[4] for x in S) / len(S) / 1000:.0f} us per sample | us per picture: " + ", ".join(f"{k} {v * us / pics:.0f}" for k, v in cnt.most_common()) + f" | a step {cnt['step'] * us / steps:.0f} us")
    own, outs, inc, rooted, n = Counter(), Counter(), Counter(), 0, 0; modown = Counter(); tree = Counter()
    for t, p, pic, st, sus, a in S:
        if ph != "all" and PH[p] not in ph.split(","): continue
        out, names, ch = chain(a); L = [Mod(m).label(f) for m, f, r in ch]
        if under and not any(re.search(under, x) for x in L): continue
        n += 1; rooted += any("drawFrame" in x or "handleEvents" in x for x in L); modown[out or ch[0][0]] += 1
        if out:
            if ch:
                m, f, r = ch[0]; t_ = Mod(m).target(r); w = t_ if isinstance(t_, str) else METH[t_[1] // 4] if t_[1] >= 0 and t_[1] % 4 == 0 and "d3d9" in [out] + names and t_[1] // 4 < 119 else out + "!" + (hex(t_[1]) if t_[1] >= 0 else "?"); outs[f"{L[0]} +{r - f:x} -> {w}"] += 1
            else: outs["? -> " + out + " " + " ".join(names[:3])] += 1
        else: own[L[0]] += 1
        for x in set(L): inc[x] += 1
        if "TREE" in E: tree[" < ".join(x.split(" ")[-1] if not x.split(" ")[-1].startswith("FUN") else x.split(" ")[0] for x in L[SKIP(L):][:int(E["TREE"])])] += 1
    per = us / pics
    print(f"phase {ph}{' under ' + under if under else ''}: {n} samples = {n * per:.0f} us per picture, {100 * rooted / max(n, 1):.0f} % followed to the main loop\nby DLL: " + ", ".join(f"{k} {100 * v / n:.1f}%" for k, v in modown.most_common(14)))
    for title, c in (("own code of the game's functions", own), ("other DLLs, by the game's call", outs), ("with everything called", inc)) + ((("innermost callers", tree),) if tree else ()):
        print(f"-- {title}: {sum(c.values()) * per if title[0] != 'w' else 0:.0f} us per picture")
        for k, v in c.most_common(top * (2 if title[0] == "w" else 1)): print(f"{100 * v / n:5.1f}% {v * per:7.1f} us  {k}")
