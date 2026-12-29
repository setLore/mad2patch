#!/usr/bin/env python3
"""memory.py EVERY TIMES: (EXTRA= of run_test.py) memory of the test game in MB, every so many seconds -> logs/mem-NAME.txt"""
import os, sys, time
tag = os.environ["MAD2RUN"].encode(); o = open(os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + f"/logs/mem-{os.environ['MAD2RUN'].split('-')[1]}.txt", "w")
for _ in range(int(sys.argv[2])):
    time.sleep(float(sys.argv[1])); n = 0
    for p in os.listdir("/proc"):
        try:
            if p.isdigit() and open(f"/proc/{p}/comm").read().startswith("Mad2") and tag in open(f"/proc/{p}/environ", "rb").read(): n += sum(int(l.split()[1]) for l in open(f"/proc/{p}/smaps_rollup") if l.startswith(("Private_Dirty", "Anonymous:")) and l.startswith("Anonymous")) // 1024
        except OSError: pass
    print(n, end=" ", file=o, flush=True)
