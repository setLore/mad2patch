#!/usr/bin/env python3
"""exits.py CAP LEVEL ... [NAME=VALUE ...]: starts each level, pauses, picks Exit Story > Yes (PAD= other buttons), 2 games side by side; says whether it crashed and whether another level was asked for and loaded, and in which step of its picture. Pictures of the end: logs/exits.png
(TAG=, TICK=1, SECS=28). MAD2ASK=0: without the fix"""
import os, subprocess, sys; from concurrent.futures import ThreadPoolExecutor; from queue import Queue; from PIL import Image
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); E = os.environ; cap = sys.argv[1]; S = dict(x.split("=", 1) for x in sys.argv[2:] if "=" in x); L = [x for x in sys.argv[2:] if "=" not in x]; secs = int(E.get("SECS", 28)); tag = E.get("TAG", "")
pad = E.get("PAD", "0:0:0:0;2000:16:0:0;2150:0:0:0;4000:2:0:0;4150:0:0:0;5000:4096:0:0;5150:0:0:0;6800:8:0:0;6950:0:0:0;7800:4096:0:0;7950:0:0:0"); Q = Queue(); P = E.get("PREFIXES", ",-c").split(","); [Q.put(x) for x in P]
def one(l):
    p = Q.get(); n = f"ex{cap}{tag}_{l}"
    try:
        r = subprocess.run(["timeout", str(secs + 12), sys.executable, H + "/fps/run_test.py", n, "0", str(secs), E.get("TICK", "1"), pad], env=dict(E, LEVEL=l, HUD="0", DXVK="d3d9.maxFrameRate = 0", MAD2CAP=cap, SHOT=str(secs - 5), PREFIX=H + "/test-prefix" + p, **S), capture_output=True, text=True).stdout
        subprocess.run(["rm", "-rf", f"{H}/test-lv/{n}"]); f = f"{H}/logs/{n}.bin.asked"; a = open(f).read().replace("\n", ", ") if os.path.exists(f) else ""
        return n, l, "CRASH " + " ".join(r.split("CRASHED:")[1].split("\n")[1:3]) if "CRASHED" in r else "no crash", a
    finally: Q.put(p)
with ThreadPoolExecutor(len(P)) as x: R = list(x.map(one, L))
o = Image.new("RGB", (4 * 330, (len(R) + 3) // 4 * 190))
for i, (n, l, c, a) in enumerate(R):
    print(f"{l:22} {c:12} {a}")
    try: im = Image.open(f"{H}/logs/{n}.png").convert("RGB"); im.thumbnail((328, 188)); o.paste(im, (i % 4 * 330, i // 4 * 190))
    except OSError: pass
o.save(f"{H}/logs/exits{tag}.png")
