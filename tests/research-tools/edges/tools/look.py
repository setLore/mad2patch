#!/usr/bin/env python3
"""look.py NAME [EVERY]: place, camera and their distance through a run"""
import numpy as np, sys
T=np.dtype([("kind","<u4"),("t","<f4"),("a","<f4"),("pos","<f4",3),("vel","<f4",3),("drawn","<f4",3),("eye","<f4",3),("b","<u4"),("act","<f4",3)])
np.set_printoptions(precision=2,suppress=True,linewidth=200)
b=open(f'./logs/{sys.argv[1]}.bin','rb').read(); r=np.frombuffer(b[:len(b)//T.itemsize*T.itemsize],T); k=r[r['kind']==0]; e=int(sys.argv[2]) if len(sys.argv)>2 else 150
print(len(k),'steps, not a number: place',int((~np.isfinite(k['pos']).all(1)).sum()),'camera',int((~np.isfinite(k['eye']).all(1)).sum()))
for i in list(range(0,len(k),e))+[len(k)-1]: print(f"{k['t'][i]:8.2f}",'place',k['pos'][i],'camera',k['eye'][i],'dist %.1f'%np.linalg.norm(k['pos'][i]-k['eye'][i]))
