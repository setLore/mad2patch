"""vcalls.py DLL OFFSET...: calls of a Direct3D 9 device method by its place in the table (heuristic: mov r,[r+OFF] followed by a call of that register, or call [r+OFF])"""
import sys, re, bisect
sys.path.insert(0, './tools')
from gamedis import Dll
D = Dll(sys.argv[1]); off = [int(x, 16) for x in sys.argv[2:]]
import subprocess, tempfile
vs, va, rs, ro = D.sec[0]
st = sorted(D.names)
import os
cache = f'./swarm/windows/dis-{sys.argv[1]}.txt'
if not os.path.exists(cache):
    with tempfile.NamedTemporaryFile(dir='./swarm/windows') as t:
        t.write(D.d[ro:ro + vs]); t.flush()
        out = subprocess.run(["objdump", "-D", "-b", "binary", "-m", "i386", "-M", "intel", "--no-show-raw-insn", f"--adjust-vma={D.base + va}", t.name], capture_output=True, text=True).stdout
    open(cache, 'w').write(out)
L = open(cache).read().splitlines()[7:]
for i, l in enumerate(L):
    for o in off:
        m = re.search(rf'mov\s+(e\w\w),DWORD PTR \[(e\w\w)\+0x{o:x}\]', l)
        c = re.search(rf'call\s+DWORD PTR \[(e\w\w)\+0x{o:x}\]', l)
        hit = bool(c)
        if m:
            for k in range(1, 14):
                if i + k < len(L):
                    if re.search(rf'call\s+{m[1]}\b', L[i + k]): hit = True; break
                    if re.search(r'\bcall\b', L[i + k]) or re.search(rf'mov\s+{m[1]},', L[i + k]): break
        if hit:
            a = int(l.split(':')[0], 16) - D.base; k = bisect.bisect(st, a) - 1
            print(hex(o), hex(a), D.names[st[k]][:110])
