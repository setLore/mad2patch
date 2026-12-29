#!/usr/bin/env python3
"""look.py CMD...: starts CMD (a run inside slot.py) and, 20 s later, says what the main thread of the game waits for (memory of descendants may be read)"""
import subprocess,sys,time,os,struct,re
c=subprocess.Popen(sys.argv[1:]); time.sleep(float(os.environ.get("AT","22")))
def desc():
    par={}
    for p in os.listdir("/proc"):
        if p.isdigit():
            try: s=open(f"/proc/{p}/stat").read(); par[int(p)]=(int(s.rsplit(")",1)[1].split()[1]), s.split("(",1)[1].rsplit(")",1)[0])
            except OSError: pass
    def anc(p):
        while p in par and p!=os.getpid(): p=par[p][0]
        return p==os.getpid()
    return [p for p in par if par[p][1]=="Mad2.exe" and anc(p)]
for p in desc():
    sc=open(f"/proc/{p}/syscall").read().split(); print(p, sc, open(f"/proc/{p}/wchan").read())
    maps=[l.split() for l in open(f"/proc/{p}/maps")]
    R=[(int(l[0].split("-")[0],16),int(l[0].split("-")[1],16),l[5] if len(l)>5 else "",int(l[2],16)) for l in maps]
    def where(a):
        for lo,hi,n,o in R:
            if lo<=a<hi: return f"{os.path.basename(n)}+{a-lo+o:#x}"
        return "?"
    m=open(f"/proc/{p}/mem","rb",0)
    if sc[0]=="168":
        m.seek(int(sc[1],16)); b=m.read(8*int(sc[2],16))
        for i in range(int(sc[2],16)):
            fd,ev,rev=struct.unpack_from("<iHH",b,8*i)
            try: l=os.readlink(f"/proc/{p}/fd/{fd}")
            except OSError as e: l=str(e)
            print("fd",fd,"events",hex(ev),"->",l)
            mm=re.match(r"socket:\[(\d+)\]",l)
            if mm: print(subprocess.run(f"ss -xp | grep {mm[1]}; ss -xpn | grep {mm[1]} | awk '{{print $8}}' | head -2 | while read i; do ss -xp | grep \" $i \"; done",shell=True,capture_output=True,text=True).stdout)
    sp=int(sc[-2],16); m.seek(sp)
    try: st=m.read(6000)
    except OSError: st=b""
    n=0
    for i in range(0,len(st)//4*4,4):
        a=struct.unpack_from("<I",st,i)[0]; w=where(a)
        if (".so" in w or ".dll" in w or ".exe" in w) and n<60: print(hex(sp+i),hex(a),w); n+=1
c.wait()
