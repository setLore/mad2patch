#!/usr/bin/env python3
"""nan.py FILE.bin ...: first NaN/inf and extreme numbers in place, speed, drawn place, eye of the records of the test build (kind 0 = after a step, 1 = picture)"""
import numpy as np, sys, os
T=np.dtype([("kind","<u4"),("t","<f4"),("a","<f4"),("pos","<f4",3),("vel","<f4",3),("drawn","<f4",3),("eye","<f4",3),("b","<u4"),("act","<f4",3)])
for f in sys.argv[1:]:
    try: b=open(f,'rb').read()
    except OSError: continue
    r=np.frombuffer(b[:len(b)//T.itemsize*T.itemsize],T); k=r[r['kind']==0]
    if not len(k): continue
    o=[]
    for w in ('pos','vel','act','eye'):
        bad=~np.isfinite(k[w]).all(1)
        if bad.any(): j=np.flatnonzero(bad)[0]; o.append(f"{w} bad from {k['t'][j]:.3f} s ({bad.sum()} steps), before {k[w][j-1] if j else None}")
    with np.errstate(all='ignore'):
        lo=np.nanmin(k['pos'][:,1]); big=np.nanmax(np.abs(k['eye'])); v=np.nanmax(np.abs(k['vel']))
    if o or '-v' in os.environ.get('NANV',''): print(os.path.basename(f), len(k), f"lowest {lo:.2f} far eye {big:.1f} fastest {v:.1f}", ' | '.join(o))
