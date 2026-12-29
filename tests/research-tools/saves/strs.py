#!/usr/bin/env python3
"""strs.py FILE.dll RVA RVA: the calls and the pushed texts (8 and 16 bit) of a piece of code"""
import re, struct, subprocess, sys, glob, os
n, a, b = sys.argv[1:]; p = next(f for f in glob.glob('./test/**/*', recursive=True) if os.path.basename(f).lower() == n.lower() + '.dll')
d = open(p, 'rb').read(); e = struct.unpack_from('<I', d, 60)[0]; k = struct.unpack_from('<H', d, e + 6)[0]; o = struct.unpack_from('<H', d, e + 20)[0]
S = [struct.unpack_from('<IIII', d, e + 24 + o + 40 * i + 8) for i in range(k)]; base = struct.unpack_from('<I', d, e + 52)[0]
def text(v):
    r = v - base
    for vs, va, rs, ro in S:
        if va <= r < va + rs:
            q = d[r - va + ro:][:160]
            w = re.match(rb'(?:[\x20-\x7e]\x00){2,}', q); c = re.match(rb'[\x20-\x7e\n]{3,}', q)
            return 'L"' + w.group().decode('utf-16le') + '"' if w else '"' + c.group().decode() + '"' if c else None
for l in subprocess.run([sys.executable, './tools/gamedis.py', n, a, b], capture_output=True, text=True).stdout.split('\n'):
    t = [text(int(x, 16)) for x in re.findall(r'0x(100[0-9a-f]{5})', l) if 'call' not in l]; t = [x for x in t if x]
    if 'call' in l or t or re.search(r'\bret\b', l): print(l[2:120].strip(), *t)
