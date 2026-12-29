#!/usr/bin/env python3
"""shut.py NAME NUMBER MS: (EXTRA= of run_test.py) closes the window MS milliseconds after the NUMBERth level was cleared away (NAME.bin.blocks), i.e. while the next one loads"""
import os, sys, time
H = "./"; f = H + "logs/" + sys.argv[1] + ".bin.blocks"; end = time.time() + 80
while time.time() < end:
    try:
        if open(f, "rb").read().count(b"PLAYER in") >= int(sys.argv[2]): break
    except OSError: pass
    time.sleep(0.005)
time.sleep(int(sys.argv[3]) / 1000); open(H + "logs/shut.txt", "a").write("%s closing %s ms after clear %s\n" % (sys.argv[1], sys.argv[3], sys.argv[2])); os.execvp("python3", ["python3", H + "fps/closegame.py", "0"])
