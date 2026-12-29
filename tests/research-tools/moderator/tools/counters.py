#!/usr/bin/env python3
"""counters.py: which scripts count steps instead of time? In swarm/engine/scripts/*.txt: lines SET ['x'] = ('x' + number) (no "Frame Rate Scale", no timer in it) and the numbers x is compared with.
Counted per step, such a wait is shorter in real time at 61-67 pictures a second (near-60 rule: one step per picture)."""
import glob, os, re, sys
S = {}      # script -> (levels, text lines)
for f in sorted(glob.glob("./swarm/engine/scripts/*.txt")):
    lev = os.path.basename(f)[:-4]; name = None
    for l in open(f, errors="replace"):
        if l.startswith("=== "):
            name = re.sub(r" \(\d+ ops\)", "", l[4:].strip()).split("/")[-1]; new = name not in S; S.setdefault(name, (set(), []))[0].add(lev); continue
        if name and new: S[name][1].append(l.rstrip())
print(len(S), "scripts")
out = []
for n, (lev, t) in S.items():
    inc = {}
    for i, l in enumerate(t):
        m = re.search(r"SET \['([^']+)'(?: \. [^\]]*)?\] = \('\1'(?: \. [^)]*?)? ([+-]) (\d+(?:\.\d+)?)\)\s*$", l)
        if m: inc.setdefault(m[1], []).append((i, m[2] + m[3]))
    for v, at in inc.items():
        cmp = [(i, re.search(r"(<=|>=|==|>|<|!=) \(?(-?\d+(?:\.\d+)?)", l[l.find(v):])) for i, l in enumerate(t) if v in l and " IF " in l]
        cmp = [float(m[2]) for i, m in cmp if m]
        big = max((abs(x) for x in cmp), default=0)
        out.append((big, n, v, [x for _, x in at][:4], sorted(set(cmp))[:8], len(lev), sorted(lev)[:3]))
for o in sorted(out, key=lambda o: -o[0]):
    if o[0] >= float(sys.argv[1] if len(sys.argv) > 1 else 10): print(*o)
