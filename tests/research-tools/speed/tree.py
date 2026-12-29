#!/usr/bin/env python3
"""tree.py NAME [PHASE=draw] [CUT=2] [DEPTH=14] [ROOT=drawFrame]: the samples as a tree from the outside in, share of the phase with everything called; branches under CUT % are left out. In brackets: own code + other DLLs called directly"""
import os, re, sys; from samples import *
mods, S = load(sys.argv[1]); ph = os.environ.get("PHASE", "draw"); cut = float(os.environ.get("CUT", 2)); root = os.environ.get("ROOT", "drawFrame" if ph == "draw" else "handleEvents"); deep = int(os.environ.get("DEPTH", 14))
SKIP = {"tfbhavoklibrary", "igutils", "fmod", "actorrtlib", "soundrtlib", "awl", "scriptinfolib"} if ph == "draw" else set(); T = {}; n = 0
for x in S:
    if PH[x[1]] not in ph.split(",") and not (ph == "draw" and PH[x[1]] == "show"): continue
    n += 1; out, names, ch = chain(x[5]); L = [Mod(m).label(f) for m, f, r in ch if m not in SKIP]
    k = max((i for i, y in enumerate(L) if re.search(root, y)), default=None)
    if k is None: L = ["(not followed)"] + L[:1][::-1]
    else: L = L[:k + 1][::-1]
    L = [y for i, y in enumerate(L) if i == 0 or y != L[i - 1]]; t = T
    for y in L: e = t.setdefault(y, [0, 0, {}]); e[0] += 1; t = e[2]
    e[1] += 1
pics = max(1, S[-1][2] - S[0][2]); per = (S[-1][0] - S[0][0]) / len(S) / pics
def show(t, d):
    for k, (a, b, c) in sorted(t.items(), key=lambda x: -x[1][0]):
        if 100 * a / n < cut or d > deep: continue
        print(f"{100 * a / n:5.1f}% {a * per:6.0f} us {'  ' * d}{k}" + (f"  [{100 * b / n:.1f}%]" if 100 * b / n >= .3 else "")); show(c, d + 1)
print(f"{n} samples, {n * per:.0f} us per picture"); show(T, 0)
