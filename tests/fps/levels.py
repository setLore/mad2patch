#!/usr/bin/env python3
"""levels.py PART OF SECONDS [TICK=1 FPS=240] (TAG=: added to the file names, for several at once): starts every level (PART of OF, e.g. 0 2 and 1 2 side by side with different PREFIX), runs and jumps around, and says for each:
crash, player there, logic steps and pictures a second, distance gone, whether the last picture is black. A line per level in logs/levels-TICK.txt"""
import os, subprocess, sys; sys.dont_write_bytecode = True
import numpy as np
from PIL import Image
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); part, of, secs = sys.argv[1:4]; tick = sys.argv[4] if len(sys.argv) > 4 else "1"; fps = sys.argv[5] if len(sys.argv) > 5 else "240"
sys.path.insert(0, H + "/fps"); from analyse import load
L = sorted(f[:-4] for f in os.listdir(H + "/test-hook/Content/Streams/win") if f.endswith(".bld") and f != "global.bld"); L = [l for l in os.environ.get("ONLY", " ".join(L)).split() if l][int(part)::int(of)]
P = "0:0:0:0;500:0:0:32767;2500:4096:0:32767;2600:0:0:32767;3000:4096:0:32767;3100:0:23170:23170;4500:16384:32767:0;4600:0:32767:0;6000:0:-32767:0;7500:32768:0:-32767;7600:0:0:-32767;9000:4096:0:0;9100:loop"
for l in L:
    n = f"L{tick}{os.environ.get("TAG", "")}_{l}"; r = subprocess.run([sys.executable, H + "/fps/run_test.py", n, fps, secs, tick, P], env=dict(os.environ, LEVEL=l, SHOT=str(float(secs) - 3)), capture_output=True, text=True).stdout; o = [l]
    subprocess.run(["rm", "-rf", f"{H}/test-lv/{n}"])
    if "CRASHED" in r: o.append("CRASH " + " ".join(r.split("CRASHED:")[1].split("\n")[1:4]))
    try: s = np.frombuffer(open(f"{H}/logs/{n}.bin.sec", "rb").read()[:], "<i4"); s = s[:len(s) // 18 * 18].reshape(-1, 18); t = s[-6:-1]; o.append(f"{len(s)} s, steps/s {np.median(t[:, 1]):.0f}, pictures/s {np.median(t[:, 2]):.0f}, blinks {s[:, 11].sum()} of {s[:, 10].sum()}, sounds stopped for the other thread {s[-1, 13]} (gone {s[-1, 14]}, by itself {s[-1, 15]}, left {s[-1, 16]}, longest wait {s[-1, 17] / 1000:.0f} ms)")
    except Exception as x: o.append(f"no log ({x})")
    try: k = load(n); k = k[k["kind"] == 0]; d = np.linalg.norm(np.diff(k["pos"], axis=0), axis=1); o.append(f"player {len(k)} steps, went {d[d < 2].sum():.0f} m, lowest {k['pos'][:, 1].min():.0f}" if len(k) else "no player")
    except Exception: o.append("no player")
    try: m = np.asarray(Image.open(f"{H}/logs/{n}.png").convert("L").crop((0, 40, 1280, 720))); o.append(f"picture {m.mean():.0f}" + (" BLACK" if m.mean() < 4 else ""))
    except Exception: o.append("no picture")
    print(" | ".join(o), flush=True); open(f"{H}/logs/levels-{tick}.txt", "a").write(" | ".join(o) + "\n")
