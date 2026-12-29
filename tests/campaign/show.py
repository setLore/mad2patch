import sys
n=sys.argv[1]; H="./logs/load_"+n
ev=[]
for l in open(H+".bin.loads"):
    a=l.split(); 
    if a[2]!="addwork": ev.append((int(a[0])/1000,a[1]+" "+a[2]))
    else: ev.append((int(a[0])/1000,a[1]+" . "+str(int(a[5],16)//1024)+"K"))
for l in open(H+".bin.asked"):
    a=l.split(); ev.append((float(a[-1]) if a[0]=="loaded" else float(a[-1]),"=== "+a[0]))
ev.sort(); t0=None; big=float(sys.argv[2]) if len(sys.argv)>2 else 15
s=[]; prev=0
for t,e in ev:
    if e.startswith("===") and "loaded" not in e: t0=t; print(); prev=t
    if t0 is None: continue
    if " . " in e and t-prev<big: prev=t; continue
    if e.startswith("===") or " . " not in e or t-prev>=big: print(f"{t-t0:8.1f} +{t-prev:6.1f}  {e}")
    prev=t
