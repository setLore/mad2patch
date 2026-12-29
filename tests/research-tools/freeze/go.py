#!/usr/bin/env python3
"""go.py SECS CASE ...  (inside slot.py): CASE = NAME|SEED|ENV ENV ...  One game after the other: the level tour with MAD2SKIP (all story levels in random order by SEED) and says what happened.
SEC= first level, LV="a b" = only these levels, MOST= ms, PTS= highest start point, TICK=, CAP="""
import os, random, re, subprocess, sys
H = "."; E = os.environ; secs = int(sys.argv[1])
ALL = re.search(r'E\.get\("ONLY", "([^"]*)"', open(H + "/fps/tour.py").read())[1].split()
ORIG = "MAD2STOP=0 MAD2GATE=0 MAD2QUIET=0 MAD2WALK=0"
def rd(f): return open(f, errors="replace").read().split("\n")[:-1] if os.path.exists(f) else []
C = sys.argv[2:]
if os.path.exists(H + "/swarm/freeze/cases.txt"): C = rd(H + "/swarm/freeze/cases.txt"); os.remove(H + "/swarm/freeze/cases.txt")      # changed while it was waiting in the queue
secs0 = secs; found = 0
for c in C:
    if "IFNONE" in c and found: print(c[:3], "not needed"); continue
    secs = int((re.findall(r"SECS=(\d+)", c) or [secs0])[0])
    n, seed, env = (c.split("|") + ["", ""])[:3]; name = "freeze_" + n; b = f"{H}/logs/{name}.bin"; env = env.replace("ORIG", ORIG)
    subprocess.run(f"rm -f {b}*", shell=True)
    L = E.get("LV", "").split() or [x for x in ALL if x.lower() != "title"]; R = random.Random(int(seed or 1)); L = [y for k in range(5 if E.get("LV") else 1) for y in R.sample(L, len(L))]; L = ["filename_" + x if not x.startswith("filename_") else x for x in L]
    e = dict(E, LEVEL=E.get("FIRST", "title"), HUD="0", DXVK="d3d9.maxFrameRate = 0", MAD2CAP=E.get("CAP", "240"), MAD2TOUR="100000000;" + ";".join(L), MAD2SKIP=f"{seed or 1}:{E.get('MOST', '2500')}:{E.get('PTS', '6')}", **dict(x.split("=", 1) for x in env.split()))
    if "NOTOUR" in e: [e.pop(k, 0) for k in ("MAD2TOUR", "MAD2SKIP")]
    if "FPS" in e: e["DXVK"] = "d3d9.maxFrameRate = " + e["FPS"]
    pre = E.get("PRE", "").split()
    r = subprocess.run(pre + ["timeout", str(secs + 20), sys.executable, H + "/fps/run_test.py", name, e.get("FPS", "0"), str(secs), e.get("TICK", "1"), E.get("PAD", "0:0:0:0")], env=e, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True).stdout
    s = rd(b + ".skip"); w = [x.split(" ", 2) for x in s]; last = int(w[-1][0]) / 1000 if w else 0
    sc = [x for x in w if x[1] == "scene"]; print(f"{n} seed {seed} [{env}]: levels {sum(x[1] == 'loaded' for x in w)}, scenes {len(sc)}, A in scenes {sum(x[1] == 'A' for x in w)}, last line at {last:.0f} s" + (f" '{s[-1]}'" if s else ""))
    lv = {}; [lv.__setitem__(x[2].split()[-1][9:], lv.get(x[2].split()[-1][9:], 0) + 1) for x in sc]; print("   scenes in:", " ".join(f"{k}:{v}" for k, v in sorted(lv.items(), key=lambda q: -q[1])[:24]))
    h = rd(b + ".hold"); print("   next channel taken away in the walk:", sum("taken" in x for x in h), "|", h[-1] if h else "-")
    st = rd(b + ".storm"); wh = [x.split() for x in rd(b + ".when")]
    if st: q = st[-1].split(); print(f"   storm: {q[1]} stopped, {q[2]} started, last line at {int(q[0]) / 1000:.0f} s")
    if wh:
        S = [x for x in wh if x[1] == "stop"]; U = [x for x in wh if x[1] == "updates"]; inn = [x for x in S if x[4] == "1"]; g = sorted(int(x[3]) for x in S)
        print(f"   stops by the other thread: {len(S)}, begun while the main thread was in FMOD's update: {len(inn)}, the update began during the stop: {sum(int(x[7]) > 0 and x[4] == '0' for x in S)}, us after the order (10/50/90 %): {[g[int(len(g) * k)] for k in (.1, .5, .9)] if g else '-'}, us a stop takes (median, most): {sorted(int(x[6]) for x in S)[len(S) // 2] if S else '-'} {max([int(x[6]) for x in S] or [0])}" + (f"; updates {U[-1][2]}, {int(U[-1][3]) / max(1, int(U[-1][2])):.0f} us each, {int(U[-1][3]) / int(U[-1][0]) * 100:.2f} % of the time" if U else ""))
    an = [x.split() for x in rd(b + ".anim")]
    if an:
        cl = [x for x in an if x[1] == "close:"]; fr = [x for x in an if x[1] == "give"]; run = lambda q, i: sum(x[i] == "3" and x[i + 1] in "01" for x in q); us = sorted(int(x[4]) for x in an if x[1] == "ready")
        print(f"   streamed animations: reads {sum(x[1] == 'read:' for x in an)}, ready after us (median, most) {(us[len(us) // 2], us[-1]) if us else '-'}, closed {len(cl)} (with a read still running {run(cl, 6)}), buffers given back {len(fr)} (read still running {run(fr, 7)})"); [print("     ", " ".join(x)) for x in [y for y in an if y[1] == "WRITTEN"][:5]]; W = sum(x[1] == "WRITTEN" for x in an); found += W; print(f"      buffers watched after they were given up: {W + sum(x[1] == 'untouched:' for x in an)}, WRITTEN INTO: {W}"); [print("     ", " ".join(x)) for x in an if x[1] in ("QUIT:", "window", "hooks", "no")]; print("     ", " ".join(([x for x in an if x[1] == "waits:"] or [["-"]])[-1]))
    if os.path.exists(b + ".hang"): print("   HANG", len(rd(b + ".hang")), "lines; first:", rd(b + ".hang")[0])
    if "CRASHED" in r: print("   CRASH", " | ".join(r.split("CRASHED:")[1].split("\n")[:6]))
    if E.get("SAY"): print(r[-600:])
    subprocess.run(["rm", "-rf", f"{H}/test-lv/{name}"])
