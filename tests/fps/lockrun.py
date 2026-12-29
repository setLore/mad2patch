#!/usr/bin/env python3
"""lockrun.py CASE ... : every case played by the test player (MAD2PLAY) several times on the test build's own clock (MAD2LOCK), 2 games side by side, and compared step by step with the original at 60 (ref).
CASE = LEVEL[:START_POINT[:SEED[:WHAT]]]. Settings: MODES="ref ref2 30 0" (0 = wild mix of fps), STEPS=2500, SECS=60 at most, WHAT=79 (see lock.h), PICS=60: also compares the picture every so many steps (0 = not), LIMIT=14; KEEP=1 keeps the logs, TAG=, SAVE=file (the save game; else tests' own)
A line per case: steps, crash, for each mode the first difference, how many things still differ at the end. Everything also goes to logs/lockrun.txt"""
import os, shutil, subprocess, sys, time; from concurrent.futures import ThreadPoolExecutor; from queue import Queue
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True; sys.path.insert(0, H + "/fps"); import locksteps, lockpics
E = os.environ; M = E.get("MODES", "ref ref2 30 0").split(); steps = E.get("STEPS", "2500"); secs = int(E.get("SECS", 60)); what = E.get("WHAT", "79"); tag = E.get("TAG", ""); PICS = E.get("PICS", "60"); Q = Queue(); [Q.put(x) for x in E.get("PREFIXES", ",-c").split(",")]
D = "/pfx/drive_c/users/steamuser/Documents/Activision/Madagascar 2/"; save = E.get("SAVE", H + "/fps/test-save"); more = dict(x.split("=", 1) for x in E.get("MORE", "").split())
def name(c, m): return f"lr{tag}_{c.replace(':', '_')}_{m}"
saves = {}; clones = {}
def one(c, m):
    l, s, seed, w = (c.split(":") + ["", "", "", ""])[:4]; p = H + "/test-prefix" + (q := Q.get()); n = name(c, m)
    try:
        for f in os.listdir(p + D): os.remove(p + D + f)
        if os.path.exists(save): shutil.copy(save, p + D + "save_game0")
        for x in ("lock", "play", "asked", "txt", "pics", "hang"):
            if os.path.exists(f"{H}/logs/{n}.bin.{x}"): os.remove(f"{H}/logs/{n}.bin.{x}")
        env = dict(E, LEVEL=l, MAD2FROM=l, HUD="0", DXVK="d3d9.maxFrameRate = 0", MAD2CAP="0", MAD2LOCK=("ref" if m == "ref" else m) + ":" + (seed or "1"), MAD2PLAY=(seed or "1") + ":" + (w or what), MAD2STEPS=steps, PREFIX=p, SHOT="", **({"MAD2PICS": PICS} if PICS else {}), **(dict(x.split("=", 1) for x in E["MORE_REF"].split()) if m == "ref" and "MORE_REF" in E else more))
        if s: env["MAD2FIRST"] = "start_point:" + s
        t = time.time(); r = subprocess.run(["timeout", str(secs + 15), sys.executable, H + "/fps/run_test.py", n, "0", str(secs), "1", "0:0:0:0"], env=env, capture_output=True, text=True).stdout; subprocess.run(["rm", "-rf", f"{H}/test-lv/{n}"]); saves[n] = b"".join(open(p + D + f, "rb").read() for f in sorted(os.listdir(p + D)))
        return m, "CRASH " + " ".join(r.split("CRASHED:")[1].split("\n")[1:3]) if "CRASHED" in r else "HANG" if os.path.exists(f"{H}/logs/{n}.bin.hang") else "" if os.path.exists(f"{H}/logs/{n}.bin.done") else "NOT FINISHED", time.time() - t
    finally: Q.put(q)
def case(x):
    c, F = x; R = [f.result() for f in F]; o = [f"{c:28}"]; bad = False
    for m, crash, t in R:
        if crash: o.append(f"{m} {crash}"); bad = True
    refs = [m for m in M if m.startswith("ref")]; noise = {'Aspect Ratio', 'HACK width mult', 'half screen width', 'half screen height', 'math scratch', 'math scratch 2', 'math scratch 3', 'button prompt area h', 'button prompt spacing', 'Random Scale'}; known = set(noise)      # the window's size arrives at some moment of real time
    def against(r, m):
        L = []; d = locksteps.compare(name(c, r), name(c, m), 0, L.append); v = locksteps.compare.views; clones[m] = sorted({k[0][1] for k in locksteps.compare.first if k in locksteps.compare.clones}); return {k: v for k, v in locksteps.compare.first.items() if k not in locksteps.compare.clones}, locksteps.compare.apart if locksteps.compare.apart > 3 else 0, d[1], d[2], d[3], v
    try:
        with LOCK:
            for r in refs[1:]:
                e, ap, pl, rnd, n, vw = against(refs[0], r); noise |= {k[0][1] for k in e} | {k[0][1] for k in e if k[0][1].startswith('math scratch')}; o.append(f"{r}: {n} steps, noise {sorted(noise - known)[:5]}{len(noise - known) if len(noise - known) > 5 else ''}" + (f" PLACES from {pl}, {ap} steps" if ap else "") + (f" random from {rnd}" if rnd else ""))
            for m in M:
                if m in refs: continue
                best = min((against(r, m) for r in refs), key=lambda x: (x[1], len({k[0][1] for k in x[0]} - noise))); e, ap, pl, rnd, n, vw = best; e = {k: v for k, v in e.items() if k[0][1] not in noise and not k[0][1].startswith('math scratch')}
                o.append(f"{m}: " + (f"same ({n})" if not e and not ap else f"{n} steps, " + (f"PLACES from {pl}, {ap} steps, " if ap else "") + (f"random from {rnd}, " if rnd else "") + f"{len(e)} DIFFER {[(k[0][1], v) for k, v in sorted(e.items(), key=lambda x: x[1])[:6]]}")); bad = bad or bool(e) or bool(ap)
                if clones.get(m): o[-1] += f" (copies differ: {clones[m][:3]})"      # things made and thrown away all the time: other places in memory, not a difference in the game
                if vw[0]: o[-1] += f" CAMERA from {vw[1]}, {vw[0]} steps"; bad = True
                sa, sb = saves.get(name(c, refs[0]), b''), saves.get(name(c, m), b''); wrong = [i for i in range(0, max(len(sa), len(sb)), 4) if sa[i:i + 4] != sb[i:i + 4]]
                if wrong: o[-1] += f" SAVE FILE differs at {[hex(x) for x in wrong[:6]]} ({len(wrong)})"; bad = True
                if PICS:
                    q, wr, worst = lockpics.compare(name(c, refs[0]), name(c, m), f"{H}/logs/{name(c, m)}.png", LIMIT); o[-1] += f" {q} pics" + (f", {len(wr)} LOOK DIFFERENT, first {min(x[2] for x in wr)}, worst {worst[0][0]:.0f}" if wr else ""); bad = bad or bool(wr)
    except Exception as e: o.append(f"no comparison ({e!r})"); bad = True
    f = f"{H}/logs/{name(c, M[0])}.bin.play"; n = sum(1 for _ in open(f, errors="replace")) if os.path.exists(f) else 0; a = f"{H}/logs/{name(c, M[0])}.bin.asked"; lv = [x.split()[0] for x in open(a) if not x.startswith("loaded")] if os.path.exists(a) else []
    o.append(f"[{n} events, levels {' '.join(lv)}, {max(t for _, _, t in R):.0f} s]"); s = " | ".join(o); print(s[:1500], flush=True); open(H + "/logs/lockrun.txt", "a").write(s + "\n")
    if not bad and not E.get("KEEP"):
        for m in M:
            for x in ("", ".pics", ".lock", ".prof", ".sec", ".names", ".play", ".asked", ".done"):
                if os.path.exists(f := f"{H}/logs/{name(c, m)}.bin{x}"): os.remove(f)
            if os.path.exists(f := f"{H}/logs/{name(c, m)}.png"): os.remove(f)
LIMIT = float(E.get("LIMIT", 14)); import threading; LOCK = threading.Lock()
C = sys.argv[1:]
with ThreadPoolExecutor(Q.qsize()) as X, ThreadPoolExecutor(2) as Y:
    J = [(c, [X.submit(one, c, m) for m in M]) for c in C]; list(Y.map(case, J))
