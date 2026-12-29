#!/usr/bin/env python3
"""loadtime.py SETTING ... : how long level changes take in real time. SETTING = CAP (with the fix) or "orig60" (TICK=0: the game's own timing, 60 fps). The same tour through ONLY="Level ..." (names as in the global scripts) in each, one game
at a time (nothing else should be running), ROUNDS=2 times. From the .asked log: seconds between a level being asked for and loaded."""
import os, subprocess, sys; from statistics import median
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); E = os.environ
L = ["filename_" + x for x in E.get("ONLY", "Waterhole IslandFever MortsAdventure DutyFree Penguins PrepareToLaunch Map RitesOfPassage FixThePlane").split()]; T = {}
for r in range(int(E.get("ROUNDS", 2))):
    for s in sys.argv[1:]:
        o = s.startswith("orig"); n = f"load_{s}_{r}"; secs = int(E.get("SECS", 90))
        env = dict(E, LEVEL="title", HUD="0", DXVK=f"d3d9.maxFrameRate = {s[4:] if o else 0}", MAD2CAP="0" if o else s, MAD2TOUR="2500;" + ";".join(L + ["filename_Title"]), PREFIX=E.get("PREFIX", H + "/test-prefix"), GAME=E.get("GAME", H + "/test-hook"))
        x = subprocess.run(["timeout", str(secs + 15), sys.executable, H + "/fps/run_test.py", n, "0", str(secs), "0" if o else "1", "0:0:0:0"], env=env, capture_output=True, text=True).stdout
        if "CRASHED" in x: print(n, "CRASH", x[:300])
        q = None
        for l in open(f"{H}/logs/{n}.bin.asked") if os.path.exists(f"{H}/logs/{n}.bin.asked") else []:
            a = l.split()
            if a[0] == "loaded": T.setdefault(q[0], {}).setdefault(s, []).append((int(a[1]) - q[1]) / 1000); q = None
            else: q = (a[0], int(a[-1]))
print(f"{'':28}" + "".join(f"{s:>16}" for s in sys.argv[1:]))
for l, d in T.items(): print(f"{l:28}" + "".join(f"{'/'.join(f'{v:.1f}' for v in d.get(s, [])):>16}" for s in sys.argv[1:]))
print(f"{'sum of the medians':28}" + "".join(f"{sum(median(d[s]) for d in T.values() if all(x in d for x in sys.argv[1:])):16.1f}" for s in sys.argv[1:]))
