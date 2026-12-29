"""pools.py SECONDS OUT: (EXTRA= of run_test.py) the memory pools of the running test game: class, flags, how much, how many -> OUT"""
import os, sys, struct, time
time.sleep(float(sys.argv[1])); tag = os.environ["MAD2RUN"].encode(); out = open(sys.argv[2], "w"); pid = 0
for p in os.listdir("/proc"):
    try:
        if p.isdigit() and open(f"/proc/{p}/comm").read().startswith("Mad2") and tag in open(f"/proc/{p}/environ", "rb").read(): pid = int(p)
    except OSError: pass
base = {}
for l in open(f"/proc/{pid}/maps"):
    a = l.split(None, 5)
    if len(a) > 5 and a[5].strip().lower().endswith((".dll", ".exe")): f = a[5].strip().split("/")[-1]; lo = int(a[0].split("-")[0], 16); base[f] = min(base.get(f, 1 << 40), lo)
mem = open(f"/proc/{pid}/mem", "rb", 0)
def rd(a, n): mem.seek(a); return mem.read(n)
def u(a): return struct.unpack("<I", rd(a, 4))[0]
import subprocess
g = base["igCore.dll"]; names = {}
for l in subprocess.run(["objdump", "-p", "./test/igCore.dll"], capture_output=True, text=True).stdout.split("\n"): pass
exec(open("./swarm/mem/vt.py").read())
def cls(o): return VT.get(u(o) - g, hex(u(o) - g))
def text(a):
    try: s = rd(a, 60); return s[:s.index(0)].decode("latin1")
    except Exception: return "?"
ctx = u(g + 0x19f048); print("context", hex(ctx), "alternative list", rd(ctx + 0x34, 1)[0], file=out)
def show(tag, p):
    if not p: print(tag, "none", file=out); return
    d = rd(p, 0x90); w = struct.unpack("<36I", d); print(tag, hex(p), cls(p), "active", d[8], "ordinal/index", hex(w[3]), hex(w[4]), "size", hex(w[5]), "align", w[6], "lock", hex(w[7]), "bytes24-2b", d[0x24:0x2c].hex(), "rest", " ".join("%x" % x for x in w[11:36]), file=out)
for i in range(0x10, 0x34, 4): 
    p = u(ctx + i)
    try: show(f"+{i:#x}", p)
    except Exception as e: print(f"+{i:#x}", hex(p), "no object", file=out)
l = u(ctx + 0x24)
try:
    n = u(l + 0xc); a = u(l + 0x14); print("list:", n, file=out)
    for i in range(min(n, 64)):
        try:
            q = u(a + 4 * i)
            if q > 0x10000: show(f"[{i}]", q)
        except Exception as e: print(i, e, file=out)
except Exception as e: print("no list", e, file=out)
print("flags: dbg hook", hex(u(g + 0x19f034)), "fail hook", hex(u(g + 0x19f038)), file=out)
