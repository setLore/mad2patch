#!/usr/bin/env python3
"""names.py FILE.heap ...: the notes of the guard-page heap with function names; the same place in the code only once (how often, which files)"""
import re, sys, bisect; sys.path.insert(0, "./tools"); sys.dont_write_bytecode = True; import gamedis
C = {}
MAP = []      # our own functions, from the linker's map of the test build (MAPFILE=, default h2.map)
import os
for l in open(os.environ.get("MAPFILE", "./swarm/mem/h2.map"), errors="replace"):
    m = re.match(r"\s*0001:([0-9a-f]{8})\s+(\S+)\s", l)
    if m: MAP.append((int(m[1], 16) + 0x1000, m[2].strip("_@").split("@")[0]))
MAP.sort()
def nm(d, r):
    if d == "mad2patch.dll": k = bisect.bisect(MAP, (r, "~")) - 1; return f"[{MAP[k][1]}+{r - MAP[k][0]:x}]" if k >= 0 else ""
    if d in ("Mad2.exe",) or d.startswith(("ntdll", "MSVCR", "kernel")): return ""
    if d not in C:
        try: D = gamedis.Dll(d[:-4]); C[d] = (sorted(D.names), D.names)
        except BaseException: C[d] = ([], {})
    s, n = C[d]; k = bisect.bisect(s, r) - 1
    if k < 0: return ""
    x = n[s[k]]; m = re.match(r"\?+([\w$]+)@(?:\?\$)?(\w+)", x); return f"[{(m[2] + '::' + m[1]) if m else x[:50]}+{r - s[k]:x}]"
seen = {}
for f in sys.argv[1:]:
    for b in re.split(r"(?m)^(?=== )", open(f, errors="replace").read()):
        if not b.startswith("== "): continue
        b = re.sub(r"(?m)^-- .*\n", "", b); m = re.search(r"(== .*?) step \w+ +(main|other thread) (\S+)", b); k = (m[1], m[3]) if m else b[:60]
        seen.setdefault(k, [0, set(), b]); seen[k][0] += 1; seen[k][1].add(f.split("/")[-1].split(".")[0])
for k, (n, fs, b) in seen.items():
    if k[1].startswith("mad2patch.dll") and nm("mad2patch.dll", int(k[1].split(":")[1], 16)).startswith("[test_tick"): print("(the test recorder itself looks at things that are gone:", k[1], "x", n, "in", " ".join(sorted(fs)) + ")"); continue
    print(re.sub(r"(\S+\.(?:dll|exe)):([0-9a-fA-F]{8})", lambda m: f"{m[1]}:{int(m[2], 16):x}{nm(m[1], int(m[2], 16))}", b.rstrip()), f"\n  x{n} in", " ".join(sorted(fs)), "\n")
print(len(seen), "places")
