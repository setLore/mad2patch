#!/usr/bin/env python3
"""monkey.py CASE ... : random play in real time (MAD2PLAY without MAD2LOCK), up to 4 games side by side. CASE = LEVEL[:SEED[:WHAT]]. SECS=100, WHAT=383 (lock.h: 1 jumps to things 2 falls 4 goals 8 pause 16 cheats 32 levels 64 hurt 256 another cap
every few seconds + stutters), TICK=0 the original logic, CAPS, MORE="NAME=VALUE ...", GAME=test-hook, PREFIXES, SAVE. A line per case: time played, levels, crash, hang (no step for 12 s), fewest steps a second. Also in logs/monkey.txt"""
import os, shutil, subprocess, sys, time; from concurrent.futures import ThreadPoolExecutor; from queue import Queue
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); E = os.environ; secs = int(E.get("SECS", 100)); tick = E.get("TICK", "1"); P = E.get("PREFIXES", ",-c").split(","); Q = Queue(); [Q.put(x) for x in P]; tag = E.get("TAG", "")
D = "/pfx/drive_c/users/steamuser/Documents/Activision/Madagascar 2/"; save = E.get("SAVE", H + "/fps/test-save"); more = dict(x.split("=", 1) for x in E.get("MORE", "").split())
def h(x): v = int(x, 16); return v - (1 << 32) if v >> 31 else v
def one(c):
    l, seed, w = (c.split(":") + ["", ""])[:3]; seed = seed or "1"; w = w or E.get("WHAT", "383"); q = Q.get(); p = H + "/test-prefix" + q; n = f"mk{tag}_{l}_{seed}_{tick}"; b = f"{H}/logs/{n}.bin"
    try:
        for f in os.listdir(p + D): os.remove(p + D + f)
        if os.path.exists(save): shutil.copy(save, p + D + "save_game0")
        for x in ("play", "asked", "txt", "names", "prof", "sec"):
            if os.path.exists(f"{b}.{x}"): os.remove(f"{b}.{x}")
        env = dict(E, LEVEL=l, MAD2FROM=l, HUD="0", DXVK="d3d9.maxFrameRate = 0", MAD2PLAY=f"{seed}:{w}", PREFIX=p, SHOT=E.get("SHOT", ""), GAME=E.get("GAME", H + "/test-hook"), **more); env.pop("SECS", 0)      # grab_all.py would make a film of that length
        r = subprocess.run(["timeout", str(secs + 20), sys.executable, H + "/fps/run_test.py", n, "0", str(secs), tick, "0:0:0:0"], env=env, capture_output=True, text=True).stdout; subprocess.run(["rm", "-rf", f"{H}/test-lv/{n}"])
    finally: Q.put(q)
    L = [x.split() for x in open(b + ".play", errors="replace")] if os.path.exists(b + ".play") else []; A = [x for x in L if len(x) > 7 and x[1] == "alive"]; ev = len(L) - len(A)
    lv = [x.split()[0] for x in open(b + ".asked") if not x.startswith("loaded")] if os.path.exists(b + ".asked") else []; rate = [h(x[2]) / 5 for x, y in zip(A[1:], A) if len(x) == 8 and len(y) == 8]
    deep = max((h(x[6]) for x in A if len(x) >= 8 and h(x[6]) != 0x7fffffff), key=lambda v: -v, default=0); steps = h(A[-1][0]) if A else 0
    out = f"{c:28} tick {tick} | {len(A) * 5} s, {steps} steps, {ev} events, {len(lv)} levels {' '.join(x.replace('filename_', '') for x in lv)[:160]} | steps/s {min(rate, default=0):.0f}..{max(rate, default=0):.0f}, lowest place {deep / 100:.0f} m"
    if "CRASHED" in r: out += " | CRASH " + " ".join(r.split("CRASHED:")[1].split("\n")[1:5]) + f" after {L[-1] if L else ''}"
    elif len(A) * 5 < secs - 30: out += f" | STOPPED? last {A[-1] if A else None}"
    print(out, flush=True); open(H + "/logs/monkey.txt", "a").write(out + "\n"); return out
if __name__ == "__main__":
    with ThreadPoolExecutor(len(P)) as X: list(X.map(one, sys.argv[1:]))
