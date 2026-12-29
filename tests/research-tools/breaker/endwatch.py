#!/usr/bin/env python3
"""endwatch.py LOG: waits until the game's process has come and gone; LOG.end: when its last event (LOG.brk) was and how long after it the game was gone; LOG.done makes run_test.py stop"""
import os, sys, time
tag = os.environ["MAD2RUN"].encode(); b = sys.argv[1]
def game():
    for p in os.listdir("/proc"):
        if p.isdigit():
            try:
                if open(f"/proc/{p}/comm").read().startswith("Mad2") and tag in open(f"/proc/{p}/environ", "rb").read() and open(f"/proc/{p}/stat").read().rsplit(")", 1)[1].split()[0] != "Z": return int(p)
            except OSError: pass
    return 0
while not game(): time.sleep(.2)
pid = game()
while os.path.exists(f"/proc/{pid}") and open(f"/proc/{pid}/stat").read().rsplit(")", 1)[1].split()[0] != "Z": time.sleep(.05)
t = time.time(); L = open(b + ".brk", errors="replace").read().strip().split("\n") if os.path.exists(b + ".brk") else [""]
q = next((x for x in L if x.split()[1:2] == ["q"]), ""); st = os.path.getmtime(b + ".sec") if os.path.exists(b + ".sec") else t; last = L[-1]; own = int(last.split()[0]) if last.split() else 0; q0 = int(q.split()[0]) if q else 0; m = os.path.getmtime(b + ".brk") if os.path.exists(b + ".brk") else t      # the last line of .brk was written at m; the q line (own - q0) ms before
time.sleep(1.5); again = game(); open(b + ".end", "w").write(f"process gone {t - m + (own - q0) / 1000:.2f} s after the window was closed (last line: {last[:60].strip()})" + (" ANOTHER PROCESS LEFT" if again else "")); open(b + ".done", "w").close()
