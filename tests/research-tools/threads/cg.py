#!/usr/bin/env python3
"""cg.py DLL locks | tree RVA [DEPTH] | callers RVA | who RVA: call graph of a DLL (direct calls), with the lock helpers of fmod marked"""
import sys,re,os,bisect,struct,subprocess,pickle
sys.path.insert(0,'./tools'); import gamedis
H='./swarm/threads/'
def load(dll):
    c=H+dll+'.pickle'
    if os.path.exists(c): return pickle.load(open(c,'rb'))
    D=gamedis.Dll(dll); vs,va,rs,ro=D.sec[0]
    p=subprocess.run(['objdump','-d','-M','intel','--no-show-raw-insn',D.path],capture_output=True,text=True).stdout
    ins=[]
    for l in p.splitlines():
        m=re.match(r'\s*([0-9a-f]{8}):\s+(.*)',l)
        if m: ins.append((int(m[1],16)-D.base,re.sub(r'\s+',' ',m[2].strip())))
    st=sorted(r for r in D.names if va<=r<va+vs)
    o=dict(ins=ins,st=st,names=D.names,imp=D.imp,base=D.base); pickle.dump(o,open(c,'wb')); return o
class G:
    def __init__(s,dll):
        o=load(dll); s.__dict__.update(o); s.addr=[a for a,_ in s.ins]
        # targets of direct calls are functions too
        t=set()
        for a,i in s.ins:
            m=re.match(r'call 0x([0-9a-f]+)',i)
            if m: t.add(int(m[1],16)-s.base)
        s.st=sorted(set(s.st)|{x for x in t if s.addr[0]<=x<=s.addr[-1]})
        s.f={}; s.cal={}
        for k,(a,i) in enumerate(s.ins):
            j=bisect.bisect(s.st,a)-1
            if j<0: continue
            s.f.setdefault(s.st[j],[]).append(k)
        for fn,ks in s.f.items():
            c=[]
            for k in ks:
                a,i=s.ins[k]
                m=re.match(r'(call|jmp) 0x([0-9a-f]+)',i)
                if m:
                    x=int(m[2],16)-s.base
                    if m[1]=='call' or x in s.f and x!=fn: c.append((a,x))
                elif i.startswith('call'):
                    m=re.search(r'ds:0x([0-9a-f]+)$',i); x=int(m[1],16)-s.base if m else None
                    c.append((a,s.imp.get(x,i[5:]) if x else i[5:]))
            s.cal[fn]=c
        s.up={}
        for fn,c in s.cal.items():
            for a,x in c:
                if isinstance(x,int): s.up.setdefault(x,[]).append((a,fn))
    def fn(s,a): return s.st[bisect.bisect(s.st,a)-1]
    def nm(s,a): return s.names.get(a,'')
    def before(s,a,n=6):
        k=bisect.bisect_left(s.addr,a); return s.ins[max(0,k-n):k]
    def body(s,fn): return [s.ins[k] for k in s.f[fn]]
if __name__=='__main__':
    g=G(sys.argv[1]); c=sys.argv[2]
    if c=='locks':
        for fn in g.st:
            L=[(a,x) for a,x in g.cal.get(fn,[]) if x in(0x867c0,0x867e0)]
            if L:
                out=[]
                for a,x in L:
                    b=g.before(a,8); r=None
                    for p,i in reversed(b):
                        m=re.match(r'push (.*)',i)
                        if m: r=m[1]; reg=r; q=p; break
                    # where does the pushed register come from
                    if r and re.fullmatch('e..',r):
                        for p,i in reversed([y for y in b if y[0]<q]):
                            m=re.match(rf'mov {r},(.*)',i)
                            if m: r=m[1].replace('DWORD PTR ',''); break
                    out.append(('+' if x==0x867c0 else '-')+str(r))
                print(hex(fn),g.nm(fn)[:50],' '.join(out))
    elif c=='tree':
        r=int(sys.argv[3],16); dep=int(sys.argv[4]) if len(sys.argv)>4 else 3; seen=set()
        def t(fn,d):
            for a,x in g.cal.get(fn,[]):
                if isinstance(x,int):
                    print('  '*d+hex(a),'->',hex(x),{0x867c0:'LOCK',0x867e0:'UNLOCK'}.get(x,g.nm(x)[:70]),'(seen)' if x in seen else '')
                    if x not in seen and d<dep and x not in(0x867c0,0x867e0): seen.add(x); t(x,d+1)
                else: print('  '*d+hex(a),'->',x[:70])
        t(r,0)
    elif c=='callers':
        r=int(sys.argv[3],16)
        for a,fn in g.up.get(r,[]): print(hex(a),'in',hex(fn),g.nm(fn)[:90])
