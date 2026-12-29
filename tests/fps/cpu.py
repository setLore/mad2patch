#!/usr/bin/env python3
"""cpu.py FROM SECONDS: (EXTRA= of run_test.py) processor time the test game uses in that span, in percent of one core -> logs/cpu-NAME.txt"""
import os, sys, time
tag = os.environ["MAD2RUN"]; H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def used():
    n = 0
    for p in os.listdir("/proc"):
        if not p.isdigit(): continue
        try:
            if tag.encode() in open(f"/proc/{p}/environ", "rb").read() and open(f"/proc/{p}/comm").read().startswith("Mad2"): f = open(f"/proc/{p}/stat").read().rsplit(")", 1)[1].split(); n += int(f[11]) + int(f[12])
        except OSError: pass
    return n / os.sysconf("SC_CLK_TCK")
time.sleep(float(sys.argv[1])); a, t = used(), time.monotonic(); time.sleep(float(sys.argv[2])); print(f"{100 * (used() - a) / (time.monotonic() - t):.0f} % of one core", file=open(f"{H}/logs/cpu-{tag.split('-')[1]}.txt", "w"))
