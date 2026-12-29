"""order.py: may the lock of the table of named objects be held while another one is wanted, and the other way round (direct calls inside igCore)"""
import re,collections
F={};N={};cur=None
for l in open('dis/igCore.txt',errors='replace'):
    m=re.match(r'===== 0x([0-9a-f]+) (.*?)   \[',l)
    if m: cur=int(m.group(1),16); F[cur]=[]; N[cur]=m.group(2); continue
    if cur is not None and re.match(r'[0-9a-f]+: ',l): F[cur].append(l)
down=collections.defaultdict(set); up=collections.defaultdict(set); takes=set()
for f,L in F.items():
    for k,l in enumerate(L):
        m=re.search(r'(?:call|jmp|j\w+) 0x([0-9a-f]+)',l)
        if m and int(m.group(1),16) in F and int(m.group(1),16)!=f: t=int(m.group(1),16); down[f].add(t); up[t].add(f)
        if re.search(r'EnterCriticalSection|WaitForSingleObject',l) or re.search(r'mov e\w\w,DWORD PTR \[e\w\w\+0x70\]',l) and any(re.search(r'call e\w\w',x) for x in L[k:k+8]): takes.add(f)
H={f for f in F if N[f].startswith('igObjectHandleManager::') and f in takes}
def walk(S,g):
    seen=set(S);q=list(S)
    while q:
        for t in g[q.pop()]:
            if t not in seen: seen.add(t); q.append(t)
    return seen
a=walk(H,up); d=walk(H,down)
print('table functions that take its lock:',sorted(N[f].split('::')[-1]+' %x'%f for f in H))
print('A take a lock and can reach the table (',len(a),'callers ):',sorted(N[f]+' %x'%f for f in (a&takes)-H))
print('B locks wanted from inside the table:',sorted(N[f]+' %x'%f for f in (d&takes)-H)[:40])
print('C file/pool/string functions that can reach the table:',sorted(N[f] for f in a if re.search(r'igFileContext|igArchive|StorageDevice|MemoryPool|StringPool|igFile::|igSemaphore',N[f]))[:30])
print('==== paths')
E=[f for f in F if N[f]=='igCriticalSection::enter']; takes|={f for e in E for f in up[e]}
def path(f,ban=()):
    P={f:None};q=collections.deque([f])
    while q:
        x=q.popleft()
        if x in H and x!=f:
            r=[]
            while x is not None: r.append(N[x].split('@')[0][-44:]); x=P[x]
            return ' > '.join(reversed(r))
        for t in sorted(down[x]):
            if t not in P and N[t] not in ban: P[t]=x; q.append(t)
gen={'igObject::release','igObject::internalRelease','igObject::destruct','igMetaObject::createInstanceRef','igMetaObject::createInstance'}
for f in sorted((a&takes)-H):
    if re.search(r'igFileContext::(update|block|stop|getDev)|Pool|String|Critical|Semaphore|Memory|destruct',N[f]): print('%x'%f,N[f][-40:],'|',path(f),'| without general release/create:',path(f,gen))
