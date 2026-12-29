#!/usr/bin/env python3
"""vma.py EVERY TIMES OUT: (EXTRA= of run_test.py) address space of the running test game, a line every so many seconds: MB reserved by the program below 4 GB (all, and without mapped files), MB really used (anonymous), number of regions, biggest hole below 2 GB, level (NAME.bin.tour)"""
import os, sys, time; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); import sound
tag = os.environ["MAD2RUN"].encode(); n = os.environ["MAD2RUN"].split("-", 1)[1].rsplit("-", 1)[0]; o = open(sys.argv[3], "w", buffering=1); t0 = time.time(); pid = 0
for _ in range(int(sys.argv[2])):
    time.sleep(float(sys.argv[1]))
    if not pid:
        for p in os.listdir("/proc"):
            try:
                if p.isdigit() and open(f"/proc/{p}/comm").read().startswith("Mad2") and tag in sound.environ(p): pid = int(p)
            except OSError: pass
        if not pid: continue
    try: M = open(f"/proc/{pid}/maps").read().split("\n"); S = open(f"/proc/{pid}/smaps_rollup").read()
    except OSError: break
    al = an = last = hole = k = 0; big = []
    for l in M:
        a = l.split(None, 5)
        if len(a) < 5: continue
        lo, hi = (int(x, 16) for x in a[0].split("-")); 
        if lo >= 1 << 32: break
        if hi <= 1 << 31: hole = max(hole, lo - last); last = hi
        if a[1].startswith("---") and hi - lo > 200 << 20 and hi > 1 << 31: continue      # Wine's own reservation of the rest
        k += 1; al += hi - lo
        if len(a) == 5 or not a[5].strip().startswith("/"): an += hi - lo
    used = next(int(x.split()[1]) for x in S.split("\n") if x.startswith("Anonymous:")) // 1024
    f = f"./logs/{n}.bin.tour"; lv = open(f).read().split("\n") if os.path.exists(f) else [""]; lv = [x for x in lv if x]
    print(f"{time.time() - t0:5.0f} s  space {al >> 20:5} MB  without files {an >> 20:5}  used {used:5}  regions {k:5}  hole<2G {hole >> 20:5}  level {len(lv)} {lv[-1].split()[-1] if lv else ''}", file=o)
