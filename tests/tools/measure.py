#!/usr/bin/env python3
"""measure.py NAME GAME_FOLDER PREFIX FPS WAIT: starts the game, waits, and reads the time step its scripts get (System::setFrameTimeDelta,
ScriptInfoLib.dll RVA 0xa2760) for 6 s. logs/NAME.png shows the real frame rate. Right speed: step = 1 / frame rate."""
import os, signal, struct, subprocess, sys, time
name, game, prefix, fps, wait = sys.argv[1:]
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
run = subprocess.Popen([H + "/tools/run.sh", game], env=dict(os.environ, PREFIX=prefix, FPS=fps, HUD="fps"), stdout=open(f"{H}/logs/{name}.log", "w"), stderr=subprocess.STDOUT, start_new_session=True)
def find():
    for p in os.listdir("/proc"):
        if p.isdigit():
            try:
                if open(f"/proc/{p}/cmdline").read().rstrip("\0").endswith("\\Mad2.exe") and f"PREFIX={prefix}\0" in open(f"/proc/{p}/environ").read(): return int(p)
            except OSError: pass
try:
    time.sleep(float(wait)); pid = find()
    if not pid: sys.exit(name + ": the game is not running")
    place = min((int(l.split("-")[0], 16) for l in open(f"/proc/{pid}/maps") if l.rstrip().lower().endswith("placementrtlib.dll")), default=0)
    def counts(): mem.seek(place + 0xb708); return struct.unpack("<2I", mem.read(8)), time.monotonic()      # (patch_scripts.py: runs, frames)
    base = min(int(l.split("-")[0], 16) for l in open(f"/proc/{pid}/maps") if l.rstrip().lower().endswith("scriptinfolib.dll"))
    mem = open(f"/proc/{pid}/mem", "rb", 0); got = []; end = time.monotonic() + 6; c0, t0 = counts()
    shot = subprocess.Popen(["python3", H + "/tools/grab.py", f"{H}/logs/{name}.png"], stdout=subprocess.DEVNULL)
    while time.monotonic() < end:
        mem.seek(base + 0xa2760); got.append(struct.unpack("<f", mem.read(4))[0]); time.sleep(.0007)
    c1, t1 = counts(); print(f"{name}: scripts run {(c1[0] - c0[0]) / (t1 - t0):.1f} times a second at {(c1[1] - c0[1]) / (t1 - t0):.1f} frames a second (0: not patched)")
    got = sorted(x for x in got if x > 0)  # (0 except while the scripts run)
    m = got[len(got) // 2]; shot.wait()
    print(f"{name}: time step the scripts get, median {m * 1000:.3f} ms (5%..95%: {got[len(got) // 20] * 1000:.3f}..{got[-len(got) // 20] * 1000:.3f}) = right for {1 / m:.0f} fps", flush=True)
finally:
    for p in os.listdir("/proc"):
        try:
            if p.isdigit() and int(p) != os.getpid() and f"PREFIX={prefix}\0" in open(f"/proc/{p}/environ").read(): os.kill(int(p), signal.SIGKILL)
        except (OSError, UnicodeDecodeError): pass
