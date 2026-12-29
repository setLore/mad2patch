#!/usr/bin/env python3
"""threads.py RUNNAME WAIT SECS: what each thread of that run's Mad2.exe does: processor use, state, where it waits"""
import os, sys, time, collections
name, wait, secs = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]); time.sleep(wait); pid = None
for p in os.listdir("/proc"):
    if p.isdigit():
        try:
            if f"mad2run-{name}-".encode() in open(f"/proc/{p}/environ", "rb").read() and open(f"/proc/{p}/cmdline").read().rstrip("\0").endswith("Mad2.exe") and "\\" in open(f"/proc/{p}/cmdline").read()[:12]: pid = p
        except OSError: pass
if not pid: sys.exit("not running")
def snap():
    o = {}
    for t in os.listdir(f"/proc/{pid}/task"):
        s = open(f"/proc/{pid}/task/{t}/stat").read(); n = s[s.index("(") + 1:s.rindex(")")]; f = s[s.rindex(")") + 2:].split(); io = open(f"/proc/{pid}/task/{t}/status").read()
        o[t] = (n, f[0], int(f[11]) + int(f[12]), int(io.split("nonvoluntary_ctxt_switches:")[0].split("voluntary_ctxt_switches:")[1]))
    return o
a = snap(); st = collections.defaultdict(collections.Counter); end = time.time() + secs; rd = open(f"/proc/{pid}/io").read()
while time.time() < end:
    for t in list(a):
        try: st[t][open(f"/proc/{pid}/task/{t}/wchan").read() or "run"] += 1
        except OSError: pass
    time.sleep(.01)
b = snap(); r2 = open(f"/proc/{pid}/io").read(); g = lambda x: int(x.split("rchar: ")[1].split()[0])
print(name, f"read {(g(r2) - g(rd)) / secs / 1e6:.2f} MB/s")
for t in sorted(b, key=lambda t: -(b[t][2] - a.get(t, b[t])[2]))[:7]:
    if t in a: print(f"  {t} {b[t][0]:16} cpu {(b[t][2] - a[t][2]) / secs:5.1f}%  waits/s {(b[t][3] - a[t][3]) / secs:7.0f}  {dict(st[t].most_common(3))}")
