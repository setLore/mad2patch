#!/usr/bin/env python3
"""steps.py NAME: length of the steps (what the game got), game time against real time, jumps of the player, and the moments when the game's clock started again"""
import numpy as np, sys, os
T=np.dtype([("kind","<u4"),("t","<f4"),("a","<f4"),("pos","<f4",3),("vel","<f4",3),("drawn","<f4",3),("eye","<f4",3),("b","<u4"),("act","<f4",3)])
f='./logs/'+sys.argv[1]+'.bin'; b=open(f,'rb').read(); r=np.frombuffer(b[:len(b)//T.itemsize*T.itemsize],T); k=r[r['kind']==0]; a=k['a']
d=np.linalg.norm(np.diff(k['pos'],axis=0),axis=1); e=np.linalg.norm(np.diff(k['eye'],axis=0),axis=1)
print(sys.argv[1],len(k),'steps',f"{k['t'][0]:.1f}..{k['t'][-1]:.1f} s; length ms min {a.min()*1e3:.2f} median {np.median(a)*1e3:.2f} max {a.max()*1e3:.2f}; negative {(a<0).sum()}; game/real {a.sum()/(k['t'][-1]-k['t'][0]):.4f}; biggest move of player {d.max():.2f} m at {k['t'][d.argmax()+1]:.2f}, camera {np.nanmax(e):.2f} m at {k['t'][int(np.nanargmax(e))+1]:.2f}; not a number {int((~np.isfinite(k['pos']).all(1)).sum())}/{int((~np.isfinite(k['eye']).all(1)).sum())}")
i=[int(x) for x in np.nonzero(a<0)[0]][:3]
for j in i: print('   around a negative step:',[round(float(x)*1e3,1) for x in a[max(0,j-3):j+4]],'at',round(float(k['t'][j]),2),'player moved',[round(float(x),3) for x in d[max(0,j-2):j+3]])
if os.path.exists(f+'.wrap'):
    for w in np.frombuffer(open(f+'.wrap','rb').read(),'<f4').reshape(-1,4)[:4]: 
        j=int(np.abs(k['t']-w[3]).argmin()); print(f"   clock {w[0]:.3f} -> {w[1]:.3f}, step {w[2]*1e3:.2f} ms, at {w[3]:.2f} s; steps around (ms)",[round(float(x)*1e3,1) for x in a[max(0,j-2):j+3]],'player moved',[round(float(x),3) for x in d[max(0,j-3):j+2]])
