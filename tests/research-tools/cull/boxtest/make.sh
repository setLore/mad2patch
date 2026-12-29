#!/bin/sh
# builds boxtest next to this file from test-hook's igSg.dll and igMath.dll and ../change2.txt
cd "$(dirname "$0")" && python3 - <<'P' && clang --target=i686-linux-gnu -O2 -msse2 -mstackrealign -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -static -nostdlib -Wall -Wno-unused -fuse-ld=lld -Wl,-z,execstack -Wl,-Ttext=0x20000000 -Wl,--image-base=0x1ff00000 main.c -o boxtest && ls -l boxtest
import sys; sys.path.insert(0,"./tools"); sys.dont_write_bytecode=True; import gamedis
D=gamedis.Dll("igSg"); M=gamedis.Dll("igMath")
def b(x): return ",".join(map(str,x))
def at(D,r,n):
    for vs,va,rs,ro in D.sec:
        if va<=r<va+rs: return D.d[ro+r-va:ro+r-va+n]
o="static const struct { u32 at, n; const u8 *b; } S[];\n"
parts=[(0x1a750,0x1b82e-0x1a750),(0x2f464,0x40),(0x45520,0x20),(0xb5440,4),(0xb53f4,4)]; o=""
for i,(r,n) in enumerate(parts): o+=f"static const u8 S{i}[]={{{b(at(D,r,n))}}};\n"
o+="static const struct { u32 at, n; const u8 *b; } S[]={"+",".join(f"{{{r},{n},S{i}}}" for i,(r,n) in enumerate(parts))+"};\n"
import struct
def exp(D,name):      # RVA of an exported name (several names may share one address)
    d=D.d; pe=struct.unpack_from("<I",d,0x3c)[0]; e=struct.unpack_from("<I",d,pe+0x78)[0]; f=lambda r:next(ro+r-va for vs,va,rs,ro in D.sec if va<=r<va+rs)
    nn,af,an,ao=struct.unpack_from("<IIII",d,f(e)+24)
    for i in range(nn):
        p=f(struct.unpack_from("<I",d,f(an)+4*i)[0]); q=d.index(b"\0",p)
        if d[p:q].decode()==name: return struct.unpack_from("<I",d,f(af)+4*struct.unpack_from("<H",d,f(ao)+2*i)[0])[0]
sub=next(r for r,n in M.names.items() if n==D.imp[0x3eabc].split("!")[-1]); v4=exp(M,D.imp[0x3eaa0].split("!")[-1])
o+=f"static const u8 SUB[]={{{b(at(M,sub,35))}}}, VEC4[]={{{b(at(M,v4,32))}}};\n"; open("image.h","w").write(o); print("igVec4f():",at(M,v4,32).hex())
P
