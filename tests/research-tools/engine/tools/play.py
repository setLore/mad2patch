#!/usr/bin/env python3
"""play.py SECONDS SETTING ... : the same real-time play in each setting, two at once if the booking has both places. SETTING = CAP (with the DLL) or origFPS (game as shipped, DXVK's limit).
Everything else by environment (LEVEL, PAD, MAD2MOUSE, MAD2KEYS, MAD2CAPS ...), NAME= start of the log's name. Leaves logs/engine_NAME_SETTING.bin; say.py reads them."""
import os, subprocess, sys
H = "."; E = os.environ; secs = sys.argv[1]; slot = E["MAD2SLOT"]; todo = sys.argv[2:]; live = []
free = [H + "/test-prefix", H + "/test-prefix-c"] if len(slot) > 1 else [H + "/test-prefix" + ("", "-c")[int(slot)]]
while todo or live:
    while todo and free:
        s = todo.pop(0); o = s.startswith("orig"); p = free.pop(0); fps = s.split("_")[0].replace("orig", "")
        env = dict(E, HUD="0", PREFIX=p, DXVK=f"d3d9.presentInterval = 0; d3d9.maxFrameRate = {fps if o else 0}", MAD2CAP="0" if o else fps, MAD2SEC=E.get("MAD2SEC", "1000"))
        live.append((s, p, subprocess.Popen(["timeout", str(int(secs) + 40), sys.executable, H + "/fps/run_test.py", f"engine_{E['NAME']}_{s}", "0", secs, "0" if o else "1", E.get("PAD", "0:0:0:0")], env=env, stdout=subprocess.PIPE, text=True)))
    s, p, x = live.pop(0); print(s, x.communicate()[0].strip()[:300], flush=True); free.append(p)
more = H + "/swarm/engine/work/more.sh"      # the rest of the same booking
if E["NAME"] == "mouse" and os.path.exists(more): os.rename(more, more + ".run"); subprocess.run(["sh", more + ".run"], env=E)
for s in sys.argv[2:]: subprocess.run(["rm", "-rf", f"{H}/test-lv/engine_{E['NAME']}_{s}"])
