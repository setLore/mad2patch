#!/usr/bin/env python3
"""who.py NAME REGEX [LEVELS=3] [PHASE=draw]: who calls the functions that match (innermost one that matches), by chains of LEVELS callers, us per picture"""
import os,re,sys; sys.path.insert(0,"./swarm/speed"); sys.dont_write_bytecode=True; from samples import *; from collections import Counter
mods,S=load(sys.argv[1]); rx=sys.argv[2]; lv=int(sys.argv[3]) if len(sys.argv)>3 else 3; ph=os.environ.get("PHASE","draw"); C=Counter(); n=0
pics=max(1,S[-1][2]-S[0][2]); per=(S[-1][0]-S[0][0])/len(S)/pics
for x in S:
    p=PH[x[1]]
    if ph!="all" and p!=ph and not (ph=="draw" and p=="show"): continue
    n+=1; out,names,ch=chain(x[5]); L=[Mod(m).label(f) for m,f,r in ch]; R=[f"{Mod(m).label(f)}+{r-f:x}" if isinstance(r,int) else Mod(m).label(f) for m,f,r in ch]
    k=next((i for i,y in enumerate(L) if re.search(rx,y)),None)
    if k is not None: C[" < ".join(R[k:k+1+lv])]+=1
t=sum(C.values()); print(f"{sys.argv[1]}: {rx}: {100*t/max(n,1):.1f} % of the phase, {t*per:.0f} us per picture")
for k,v in C.most_common(int(os.environ.get("TOP",12))): print(f"{100*v/n:5.1f}% {v*per:6.1f} us  {k}")
