#!/usr/bin/env python3
"""passes.py NAME [FROM TO]: a picture cut at every change of the render target (logs/NAME.bin.passes, MAD2D3D=1): draw calls, triangles, time of each part; seconds FROM..TO (default: the last 5)"""
import sys, numpy as np
a=np.frombuffer(open(f"./logs/{sys.argv[1]}.bin.passes","rb").read(),"<u4"); a=a[:len(a)//216*216].reshape(-1,24,9).astype(float); a=a[int(sys.argv[2]):int(sys.argv[3])] if len(sys.argv)>3 else a[-6:-1]
p=a[:,0,4].sum() or 1; print(f"{sys.argv[1]}: {p:.0f} pictures")
for i in range(24):
    x=a[:,i]; n=x[:,4].sum()
    if n: print(f"  part {i}: {x[:,1].max():.0f}x{x[:,2].max():.0f} format {x[:,3].max():.0f}, in {100*n/p:.0f} % of the pictures; there: {x[:,5].sum()/n:.1f} draw calls, {x[:,6].sum()/n:.0f} triangles, {x[:,7].sum()/n:.1f} clears, {x[:,8].sum()/n:.0f} us")
