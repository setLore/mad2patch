import sys; sys.path.insert(0,'fps'); sys.dont_write_bytecode=True
from analyse import *
for n in sys.argv[1:]:
    r=load(n); k=r[r['kind']==0]; f=r[r['kind']==1]; p=k['pos'].astype(float); t=k['t'].astype(float); ft=f['t'].astype(float); dt=np.diff(ft)*1000
    j=[i for i in np.flatnonzero(np.sqrt((np.diff(p,axis=0)**2).sum(1))>3) if t[i+1]>33]; print('==',n)
    for a,b in zip([-1]+j,j): 
        q=(t>t[b]-3)&(t<=t[b]); s=np.hypot(k['vel'][q][:,0],k['vel'][q][:,2]); still=(s<.5)[::-1]; st=int(np.argmin(still)) if (~still).any() else len(still)
        print('  %.2f: %s -> %s; %.2f s since the last, stood still for %.2f s before, pictures/s in the last .4 s %d'%(t[b+1],p[b].round(1),p[b+1].round(1),t[b+1]-(t[a+1] if a>=0 else 0),st/60,((ft>t[b]-.4)&(ft<=t[b])).sum()/.4))
    for s in np.arange(34,52,1.0):
        q=(t>=s)&(t<s+.1)
        if q.any(): print('   %.0f %s'%(s,p[q][0].round(1)),end='')
    print()
