#!/usr/bin/env python3
"""run_test.py NAME FPS SECONDS [TICK=1] [PAD] [LEVEL]: starts test-hook (with the test mad2patch.dll) on a hidden screen, writes logs/NAME.bin and logs/NAME.png, and kills only
what it started. TICK=0: the game's own timing. Records: kind (0 tick, 1 drawn frame), t, a (tick: step), body pos, vel, drawn pos, camera, buttons."""
import os, re, signal, subprocess, sys, time; sys.dont_write_bytecode = True; import sound
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); name, fps, secs = sys.argv[1:4]; tick = sys.argv[4] if len(sys.argv) > 4 else "1"; pad = sys.argv[5] if len(sys.argv) > 5 else ""
import fcntl      # at most two games at once, started 4 s apart: slot.py gives out the places
SLOT = os.environ.get("MAD2SLOT", "")
if not SLOT: sys.exit(f"{name}: test games start only through a place in the queue: python3 fps/slot.py --as=WHO [--dll=FILE] COMMAND ... (see fps/slot.py)")
pre = os.environ.get("MAD2PFX") or (os.environ.get("PREFIX", H + "/test-prefix-c") if len(SLOT) > 1 else H + "/test-prefix" + ("", "-c")[int(SLOT)]); os.environ["PREFIX"] = pre      # MAD2PFX: a prefix of its own (another Proton)
one = open(f"{H}/logs/.in{os.path.basename(pre)}", "a"); fcntl.flock(one, fcntl.LOCK_EX)      # never two in the same prefix
gate = open(f"{H}/logs/.start", "a+"); fcntl.flock(gate, fcntl.LOCK_EX); gate.seek(0); since = time.time() - float(gate.read() or 0); time.sleep(max(0, min(4, 4 - since))); gate.truncate(0); gate.write(str(time.time())); gate.close()
tag = f"mad2run-{name}-{os.getpid()}"; G = os.environ.get("GAME", H + "/test-hook"); prefix = os.environ.get("PREFIX", H + "/test-prefix-c"); shot = os.environ.get("SHOT", "")      # seconds; several: "20 35 50" -> NAME.png, NAME-2.png ...
log = f"{H}/logs/{name}.bin"
if os.environ.get("LEVEL"):      # LEVEL=name: a copy of the game that starts there (files shared with G)
    L = f"{H}/test-lv/{name}"; subprocess.run(["rm", "-rf", L]); os.makedirs(H + "/test-lv", exist_ok=True); subprocess.run(["cp", "-a", "--reflink=auto", G, L], check=True)
    x = open(L + "/alchemy.xml").read(); open(L + "/alchemy.xml", "w").write(re.sub(r'startLevel *= *"[^"]*"', f'startLevel ="{os.environ["LEVEL"]}"', x)); G = L
for f in (log, log + '.txt', log + '.done', log + '.hang', log[:-3] + 'png'):
    if os.path.exists(f): os.remove(f)
env = dict(os.environ, MAD2RUN=tag, PREFIX=prefix, FPS=fps, HUD=os.environ.get("HUD", "fps"), MAD2TICK=tick, MAD2PAD=pad, MAD2LOG="Z:" + log.replace("/", "\\"))
env.pop("WAYLAND_DISPLAY", None); env.pop("DISPLAY", None)
grab = "; ".join(f"sleep {b - a}; python3 {H}/fps/grab_all.py {H}/logs/{name}{f'-{i + 1}' if i else ''}.png" for i, (a, b) in enumerate(zip([0] + [float(x) for x in shot.split()], [float(x) for x in shot.split()]))) or "true"
if os.environ.get("VIDEO"):      # VIDEO=from:seconds -> NAME.mkv, 60 pictures a second
    a, b = os.environ["VIDEO"].split(":"); grab = f"({grab}) & sleep {a}; SECS={b} python3 {H}/fps/grab_all.py {H}/logs/{name}.mkv"
wm = os.environ.get("WM", ""); n = 60 + os.getpid() % 900; other = f"{wm} {n} >{H}/logs/{name}.wm 2>&1 &\nsleep 2\nexport DISPLAY=:{n}; unset XAUTHORITY WAYLAND_DISPLAY\n" if wm else ""      # WM=script: a screen of its own with another window manager; SIZE=1920x1080
inner = f"/tmp/{tag}.sh"; open(inner, "w").write(f"#!/bin/sh\n{other}({grab}) &\n({os.environ.get("EXTRA", "true")}) &\nexec {H}/tools/run.sh {G}\n"); os.chmod(inner, 0o755)
subprocess.Popen(["dbus-run-session", "kwin_wayland", "--virtual", "--width", os.environ.get("SIZE", "1280x720").split("x")[0], "--height", os.environ.get("SIZE", "1280x720").split("x")[1], "--xwayland", "--no-lockscreen", "--socket", tag, "--exit-with-session", inner],
                 env=env, stdout=open(f"{H}/logs/{name}.log", "w"), stderr=subprocess.STDOUT, start_new_session=True)
def mine():
    for p in os.listdir("/proc"):
        if p.isdigit() and int(p) != os.getpid():
            try:
                if f"MAD2RUN={tag}\0".encode() in sound.environ(p): yield int(p)
            except OSError: pass
try:
    end = time.monotonic() + float(secs)
    while time.monotonic() < end and not os.path.exists(log + '.txt') and not os.path.exists(log + '.done'):
        time.sleep(.5)
        if os.path.exists(log + '.hang') and time.time() - max(os.path.getmtime(f) for f in (log, log + '.hang', log + '.play', log + '.sec') if os.path.exists(f)) > 60: print(name, "HUNG: nothing written for 60 s, see", log + '.hang'); break
finally:
    for _ in range(3):
        for p in list(mine()):
            try: os.kill(p, signal.SIGKILL)
            except OSError: pass
        time.sleep(.3)
    os.remove(inner)
if os.path.exists(log + ".txt"): print(name, "CRASHED:", open(log + ".txt").read()[:1500])
print(name, "log bytes:", os.path.getsize(log) if os.path.exists(log) else None)
