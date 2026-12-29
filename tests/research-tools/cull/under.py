#!/usr/bin/env python3
"""under.py NAME REGEX+OFF: what is called at that place (function matching REGEX, return address FUNC+OFF): next functions inward and the innermost, us per picture"""
import os,re,sys; sys.path.insert(0,"./swarm/speed"); sys.dont_write_bytecode=True; from samples import *; from collections import Counter
mods,S=load(sys.argv[1]); rx,off=sys.argv[2].rsplit("+",1); off=int(off,16); C=Counter(); I=Counter(); n=0
pics=max(1,S[-1][2]-S[0][2]); per=(S[-1][0]-S[0][0])/len(S)/pics
for x in S:
    p=PH[x[1]]
    if p not in ("draw","show"): continue
    n+=1; out,names,ch=chain(x[5]); L=[(Mod(m).label(f),r-f if isinstance(r,int) else -1) for m,f,r in ch]
    k=next((i for i,(y,o) in enumerate(L) if re.search(rx,y) and o==off),None)
    if k: C[" < ".join(y for y,o in L[max(0,k-2):k])]+=1; I[L[0][0]]+=1
for T,t in ((C,"called there"),(I,"innermost")):
    print("--",t,f"{sum(T.values())*per:.0f} us")
    for k,v in T.most_common(int(os.environ.get("TOP",10))): print(f"{100*v/n:5.1f}% {v*per:6.1f} us  {k[:150]}")
