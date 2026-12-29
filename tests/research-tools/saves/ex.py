#!/usr/bin/env python3
"""ex.py NAMEPART ...: for each version of the game: the first 24 bytes of the exported functions with that text in the name, and who imports them"""
import glob, os, struct, sys
def pe(p):
    d=open(p,'rb').read(); e=struct.unpack_from('<I',d,0x3c)[0]; n=struct.unpack_from('<H',d,e+6)[0]; o=struct.unpack_from('<H',d,e+20)[0]
    S=[struct.unpack_from('<8sIIII',d,e+24+o+40*i) for i in range(n)]
    f=lambda r: next((r-s[2]+s[4] for s in S if s[2]<=r<s[2]+max(s[1],s[3])),None)
    return d,e,f
for name,root in (("int","game-original"),("ru","other-versions/mad2RUSSIAN"),("pl","other-versions/mad2POLISH"),("cz","other-versions/mad2CZECH")):
    for p in sorted(glob.glob(root+"/**/*",recursive=True)):
        if not p.lower().endswith((".dll",".exe")) or os.path.getsize(p)>2e7: continue
        d=open(p,'rb').read()
        if not any(a.encode() in d for a in sys.argv[1:]): continue
        try: d,e,f=pe(p); x=struct.unpack_from('<I',d,e+24+96)[0]
        except Exception: continue
        hit=0
        if x:
            q=f(x); nn=struct.unpack_from('<I',d,q+24)[0]; af,an,ao=struct.unpack_from('<III',d,q+28)
            for i in range(nn):
                r=f(struct.unpack_from('<I',d,f(an)+4*i)[0]); nm=d[r:d.index(b'\0',r)].decode('latin1')
                if any(a in nm for a in sys.argv[1:]): a=struct.unpack_from('<I',d,f(af)+4*struct.unpack_from('<H',d,f(ao)+2*i)[0])[0]; hit=1; print(name,os.path.basename(p),hex(a),nm[:70],d[f(a):f(a)+24].hex(' '))
        if not hit: print(name,"imported by",os.path.basename(p))
