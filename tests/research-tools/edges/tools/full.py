#!/usr/bin/env python3
"""full.py DLL ...: whole disassembly with names into swarm/edges/dis/DLL.txt ("== rva name" before each function, thunks resolved)"""
import sys, re, os; sys.dont_write_bytecode=True; H='.'; sys.path.insert(0,H+'/tools'); import gamedis, subprocess, struct
def run(name):
    D=gamedis.Dll(name); vs,va,rs,ro=D.sec[0]; out=open(f'{H}/swarm/edges/dis/{name}.txt','w')
    raw=f'{H}/swarm/edges/dis/{name}.raw'; open(raw,'wb').write(D.d[ro:ro+min(rs,vs)])
    p=subprocess.Popen(["objdump","-D","-b","binary","-m","i386","-M","intel","--no-show-raw-insn",f"--adjust-vma={D.base+va}",raw],stdout=subprocess.PIPE,text=True)
    thunk={}
    T=D.d[ro:ro+rs]
    for r in D.names:
        o=r-va
        if 0<=o<len(T)-5 and T[o]==0xe9: thunk[r]=(r+5+struct.unpack_from('<i',T,o+1)[0])&0xffffffff
    hx=re.compile(r'0x([0-9a-f]{6,8})')
    for l in p.stdout:
        m=re.match(r'\s*([0-9a-f]+):\t(.*)',l)
        if not m: continue
        a=int(m[1],16)-D.base; t=re.sub(r'\s+',' ',m[2].strip())
        if t=='int3': continue
        if a in D.names and a not in thunk: out.write(f'== {a:x} {D.names[a][:200]}\n')
        note=''
        for q in hx.finditer(t):
            r=int(q[1],16)-D.base; r2=thunk.get(r,r)
            if r in D.imp: note=D.imp[r]
            elif r2 in D.names: note=(f'[{r2:x}] ' if r2!=r else '')+D.names[r2]
            elif 'ds:' in t and re.search(r'\bf\w+ |ss |ps |sd ',t):
                o=D.off(r)
                if o:
                    try: note='%g'%struct.unpack_from('<d' if 'QWORD' in t or 'sd ' in t.split(' ')[0]+' ' else '<f',D.d,o)[0]
                    except Exception: pass
        t=hx.sub(lambda q: '0x%x'%(int(q[1],16)-D.base) if D.base<=int(q[1],16)<D.base+0x2000000 else q[0],t)
        out.write(f'{a:x}: {t}'+(f' ; {note[:150]}' if note else '')+'\n')
    os.remove(raw); out.close()
for n in sys.argv[1:]: run(n); print(n, os.path.getsize(f'{H}/swarm/edges/dis/{n}.txt')//1000,'kB')
