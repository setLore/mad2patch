import sys,glob,os,struct,re
sys.path.insert(0,'tools')
import gamedis
want=re.compile(sys.argv[1])
for f in sorted(set(glob.glob('game-original/*.dll')+glob.glob('game-original/*.exe')+glob.glob('game-original/rtplugins/*.dll')+glob.glob('game-original/commonplugins/*.dll'))):
    d=open(f,'rb').read(); e,=struct.unpack_from('<I',d,60); n,=struct.unpack_from('<H',d,e+6); o,=struct.unpack_from('<H',d,e+20)
    sec=[struct.unpack_from('<IIII',d,q+8) for q in range(e+24+o,e+24+o+40*n,40)]
    off=lambda r: next((r-va+ro for vs,va,rs,ro in sec if va<=r<va+max(vs,rs)),None)
    cs=lambda p:d[p:d.index(b'\0',p)].decode(errors='replace')
    r,=struct.unpack_from('<I',d,e+24+104)
    if not r: continue
    p=off(r); out=[]; dl=[]
    while True:
        a,_,_,nm,ft=struct.unpack_from('<IIIII',d,p); p+=20
        if not nm: break
        dl.append(cs(off(nm))); i=0
        while True:
            v,=struct.unpack_from('<I',d,off(a or ft)+4*i)
            if not v: break
            s=cs(off(nm))+'!'+(f'#{v&0xffff}' if v>>31 else cs(off(v)+2)); i+=1
            if want.search(s): out.append(s.split('!',1)[1] if len(sys.argv)>2 else s)
    if out: print(os.path.basename(f),':',', '.join(out))
