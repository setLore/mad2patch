#!/usr/bin/env python3
"""play.py NAME PART OF [SEED] [WHAT]: (inside one place of slot.py) part PART of OF of all levels, each played by the test player on the test build's own clock at 240 fps (MODE=) with the guard-page heap (HEAP=3:0).
One line per level: how many steps, crash, what the heap noted. STEPS=900 SECS=45. Notes: logs/hp_NAME_LEVEL.bin.heap (put names to them with names.py)"""
import os, shutil, subprocess, sys, time; H = "."; E = os.environ
name, part, of = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); seed = sys.argv[4] if len(sys.argv) > 4 else "5"; what = sys.argv[5] if len(sys.argv) > 5 else "79"; secs = int(E.get("SECS", 45)); steps = E.get("STEPS", "900"); p = E["PREFIX"]
L = E["ONLY"].split() if "ONLY" in E else sorted(f[:-4] for f in os.listdir(H + "/logs/scripts") if f.endswith(".txt") and "global" not in f); D = p + "/pfx/drive_c/users/steamuser/Documents/Activision/Madagascar 2/"; more = dict(x.split("=", 1) for x in E.get("MORE", "").split())
for l in L[part::of]:
    n = f"hp_{name}_{l}"
    for f in os.listdir(D): os.remove(D + f)
    shutil.copy(H + "/fps/test-save", D + "save_game0")
    for x in ("lock", "play", "asked", "txt", "pics", "hang", "heap", "done"):
        if os.path.exists(f"{H}/logs/{n}.bin.{x}"): os.remove(f"{H}/logs/{n}.bin.{x}")
    s = "3" if l == "title" else seed; w = str(int(what) & ~3) if l.lower().startswith("golf") or l == "ConvoyChase" else what; t = time.time()
    env = dict(E, LEVEL=l, MAD2FROM=l, HUD="0", DXVK="d3d9.maxFrameRate = 0", MAD2CAP="0", MAD2LOCK=E.get("MODE", "240") + ":" + s, MAD2PLAY=s + ":" + w, MAD2STEPS=steps, SHOT="", MAD2HEAP=E.get("HEAP", "3:0"), **more)
    r = subprocess.run(["timeout", str(secs + 15), sys.executable, H + "/fps/run_test.py", n, "0", str(secs), "1", "0:0:0:0"], env=env, capture_output=True, text=True).stdout; subprocess.run(["rm", "-rf", f"{H}/test-lv/{n}"])
    h = open(f"{H}/logs/{n}.bin.heap", errors="replace").read() if os.path.exists(f"{H}/logs/{n}.bin.heap") else ""; k = h.count("\n== "); end = "done" if os.path.exists(f"{H}/logs/{n}.bin.done") else "stopped by the time limit"
    print(f"{l:28} {time.time() - t:4.0f} s {end}{' HANG' if os.path.exists(f'{H}/logs/{n}.bin.hang') else ''}{' CRASH ' + ' '.join(r.split('CRASHED:')[1].split(chr(10))[1:4])[:200] if 'CRASHED' in r else ''}  notes: {k}", flush=True)
