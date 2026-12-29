#!/usr/bin/env python3
"""loads.py ROUNDS SETTING ... : seconds from a level being asked for to loaded, one game at a time (book both places: nothing else may run). SETTING = CAP, CAP_L (MAD2LOADCAP=1: 60 pictures a second while loading) or origFPS (the untouched timing, DXVK's limit).
Order turned round in every second round. "loads.py 0 SETTING ..." only prints what is there."""
import os, subprocess, sys; from statistics import median
H = "."; E = os.environ; L = ["filename_" + x for x in E.get("ONLY", "Waterhole IslandFever MortsAdventure DutyFree Penguins PrepareToLaunch Map RitesOfPassage FixThePlane").split()]; T = {}; n = int(sys.argv[1]); S = sys.argv[2:]
for r in range(n):
    for s in S[:: -1 if r & 1 else 1]:
        o = s.startswith("orig"); fps = s.split("_")[0].replace("orig", ""); name = f"engine_load_{s}_{r}"
        env = dict(E, LEVEL="title", HUD="0", PREFIX=H + "/test-prefix", DXVK=f"d3d9.presentInterval = 0; d3d9.maxFrameRate = {fps if o else 0}", MAD2CAP="0" if o else fps, MAD2TOUR=E.get("STAY", "1500") + ";" + ";".join(L + ["filename_Title"]))
        if s.endswith("_L"): env["MAD2LOADCAP"] = "1"
        x = subprocess.run(["timeout", "80", sys.executable, H + "/fps/run_test.py", name, "0", E.get("SECS", "55"), "0" if o else "1", "0:0:0:0"], env=env, capture_output=True, text=True).stdout
        if "CRASHED" in x: print(name, "CRASH", x[:300], flush=True)
        subprocess.run(["rm", "-rf", f"{H}/test-lv/{name}"])
import glob
for f in sorted(glob.glob(H + "/logs/engine_load_*.bin.asked")):
    s = os.path.basename(f)[12:-10]; s = s[:s.rindex("_")]; q = None
    if s not in S: continue
    for l in open(f):
        a = l.split()
        if a[0] == "loaded":
            if q: T.setdefault(q[0], {}).setdefault(s, []).append((int(a[1]) - q[1]) / 1000)
            q = None
        else: q = (a[0], int(a[-1]))
print(f"{'':24}" + "".join(f"{s:>18}" for s in S))
for l, d in T.items(): print(f"{l:24}" + "".join(f"{'/'.join(f'{v:.2f}' for v in d.get(s, [])):>18}" for s in S))
full = [d for d in T.values() if all(d.get(s) for s in S)]
print(f"{'sum of means, ' + str(len(full)) + ' levels':24}" + "".join(f"{sum(sum(d[s]) / len(d[s]) for d in full):18.3f}" for s in S))
