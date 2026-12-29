#!/usr/bin/env python3
"""anat.py NAME MOST [FPS]: one game that goes through levels; prints the parts of every load. Run through slot.py --dll=the test build"""
import os, subprocess, sys
H = "."; E = os.environ; n = "load_" + sys.argv[1]; L = ["filename_" + x for x in E.get("ONLY", "Waterhole IslandFever MortsAdventure DutyFree Penguins PrepareToLaunch Map RitesOfPassage FixThePlane").split()]
env = dict(E, LEVEL="title", HUD="0", DXVK="d3d9.presentInterval = 0; d3d9.maxFrameRate = 0", MAD2CAP=sys.argv[3] if len(sys.argv) > 3 else "240", MAD2MOST=sys.argv[2], MAD2MARK="1", MAD2TOUR=E.get("STAY", "1500") + ";" + ";".join(L + ["filename_Title"]))
x = subprocess.run(["timeout", "85", sys.executable, H + "/fps/run_test.py", n, "0", E.get("SECS", "50"), "1", "0:0:0:0"], env=env, capture_output=True, text=True).stdout
print(x[-300:]); subprocess.run(["rm", "-rf", f"{H}/test-lv/{n}"])
