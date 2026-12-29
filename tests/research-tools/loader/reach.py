"""reach.py: static data (and calls through tables) that the functions called for every loaded object can write. Walks direct and imported calls through dis/*.txt"""
import re,sys,glob,collections
F={}; name={}; start={}
for f in glob.glob('dis/*.txt'):
    d=f[4:-4]; cur=None
    for l in open(f,errors='replace'):
        m=re.match(r'===== 0x([0-9a-f]+) (.*?)   \[',l)
        if m: cur=(d,int(m.group(1),16)); F[cur]=[]; name.setdefault(m.group(2),[]).append(cur); start[cur]=m.group(2); continue
        if cur and re.match(r'[0-9a-f]+: ',l): F[cur].append(l.rstrip())
stop=re.compile(r'igMemoryPool::|igMemoryContext::|igCriticalSection|igStringHelper|userRelease|arkRegister|getClassMeta|igMemory::|FUN_2006e0|igInternalStringPool|igStringRef|igSemaphore|instantiateFromPool|instantiateRefFromPool|createInstance|igMetaObject::|getMetaField|igSmartPointerAssign|igObject::release|igObject::ref|::getInstance|ArkCore_function|igAssert|igReport|MemoryPool\w*_function')
seen={}; q=collections.deque()
for x in sys.argv[1:]:
    d,a=x.split(':'); k=(d,int(a,16)); q.append((k,None))
while q:
    k,p=q.popleft()
    if k in seen or k not in F: continue
    seen[k]=p
    for l in F[k]:
        m=re.search(r'(call|jmp) 0x([0-9a-f]+)(?: ; (.*))?$',l)
        if m:
            t=(k[0],int(m.group(2),16))
            if t in F and not stop.search(start.get(t,'')): q.append((t,k))
            continue
        m=re.search(r'(call|jmp) DWORD PTR ds:0x[0-9a-f]+ ; (.*)$',l)
        if m and not stop.search(m.group(2)):
            for t in name.get(m.group(2),[])[:1]: q.append((t,k))
W=re.compile(r': (?:lock )?(mov|add|sub|inc|dec|or|and|xchg|xadd|fstp|fst|movss|movaps) (?:\w+ PTR )?ds:0x([0-9a-f]+)')
print(len(seen),'functions')
for k in sorted(seen):
    for l in F[k]:
        m=W.search(l)
        if m:
            path=[]; c=k
            while c and len(path)<5: path.append(start.get(c,'?').split('::')[-2:] and '::'.join(start.get(c,'?').split('::')[-2:])); c=seen[c]
            print(k[0],l[:88],'|',' < '.join(path))
