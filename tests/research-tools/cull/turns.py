#!/usr/bin/env python3
"""turns.py NAME ... [FROM=15 TO=99]: before/after from runs with MAD2TURN: pairs of times as shipped / with the change next to each other, us a picture in drawFrame"""
import sys,os,statistics as st
A,B=float(os.environ.get("FROM",12)),float(os.environ.get("TO",99)); STEP=float(os.environ.get("STEP",0.4))      # seconds since the first picture: counted by the times of 0.4 s
for n in sys.argv[1:]:
    L=[list(map(int,l.split())) for l in open(f"./logs/{n}.bin.turn") if len(l.split())==4]
    L=[(a,i*STEP,c,d/1000) for i,(a,b,c,d) in enumerate(L) if A<=i*STEP<=B]; P=[]
    for i in range(1,len(L)-1):
        if L[i][0]==1 and L[i-1][0]==0 and L[i+1][0]==0: P.append(((L[i-1][3]+L[i+1][3])/2,L[i][3]))
    if len(P)<3: print(n,"too few"); continue
    old,new=st.median(p[0] for p in P),st.median(p[1] for p in P); d=[100*(1-b/a) for a,b in P]
    print(f"{n:14s} {len(P):3d} pairs: as shipped {old:7.1f} us a picture, changed {new:7.1f} us: {st.mean(d):5.2f} % less (+-{st.stdev(d)/len(d)**.5*2:.2f}; single pairs {min(d):.1f}..{max(d):.1f})")
