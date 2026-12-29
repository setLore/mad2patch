#!/usr/bin/env python3
"""snd.py CASE ...: (inside one place of slot.py) the game with awkward sound devices, 60 s of random play each (LV=, SECS=, WHAT=, SEED=). Uses a second silent sound server (logs/.snd2N), never the PC's own sound.
none = no sound device at all; die = the device disappears after 20 s; stop = it stands still from second 20 to 50 (does not answer); s51, s71, mono = other speakers; r192, r44 = 192000 / 44100 Hz. Result per case: steps, hang, crash, sounds"""
import os, shutil, signal, subprocess, sys, threading, time; sys.dont_write_bytecode = True; H = "."; sys.path.insert(0, H + "/fps"); import sound
E = os.environ; p = E["PREFIX"]; sound.D = H + "/logs/.snd2" + E["MAD2SLOT"]; sound.SERVER = f"unix:{sound.D}/pulse/native"; CONF = sound.CONF; secs = int(E.get("SECS", 60)); L = E.get("LV", "BraveNewWild").split(); seed = E.get("SEED", "3"); what = E.get("WHAT", "383")
def server(rate=48000, pos="FL FR"):
    sound.stop(); sound.CONF = CONF.replace("default.clock.rate = 48000", f"default.clock.rate = {rate}").replace("audio.position = [ FL FR ]", f"audio.position = [ {pos} ]").replace('node.name = "mad2-silence"', f'node.name = "mad2-silence", audio.rate = {rate}'); assert sound.start(), "no server"
def pids(): return [int(x) for x in open(sound.D + "/pids").read().split()]
def reg(none):      # HKCU\\Software\\Wine\\Drivers, Audio="": no sound device at all. Wine writes the file anew when the last program of the prefix ends, so wait for that first
    f = p + "/pfx/user.reg"
    for _ in range(60):
        if not any(x.isdigit() and server_of(x) for x in os.listdir("/proc")): break
        time.sleep(.5)
    else: raise SystemExit("the prefix is still in use")
    s = open(f, encoding="utf-8", errors="surrogateescape").read().replace('"Audio"=""\n', "")
    if none: s = s.rstrip("\n") + "\n\n[Software\\\\Wine\\\\Drivers] 1\n\"Audio\"=\"\"\n"
    open(f, "w", encoding="utf-8", errors="surrogateescape").write(s)
def server_of(x):
    try: return open(f"/proc/{x}/comm").read().strip() == "wineserver" and f"WINEPREFIX={p}/".encode() in open(f"/proc/{x}/environ", "rb").read()
    except OSError: return False
for c in sys.argv[1:]:
    for l in L:
        reg(c == "none"); server({"r192": 192000, "r44": 44100, "r96": 96000}.get(c, 48000), {"s51": "FL FR FC LFE RL RR", "s71": "FL FR FC LFE RL RR SL SR", "mono": "MONO"}.get(c, "FL FR")); Q = pids()
        def act(sig, q):
            for x in q:
                try: os.kill(x, sig)
                except OSError: pass
        T = [threading.Timer(35, act, (signal.SIGKILL, Q))] if c == "die" else [threading.Timer(35, act, (signal.SIGSTOP, Q)), threading.Timer(60, act, (signal.SIGCONT, Q))] if c == "stop" else []
        for t in T: t.start()
        r = subprocess.run([sys.executable, H + "/fps/monkey.py", f"{l}:{seed}:{what}"], env=dict(E, PULSE_SERVER=sound.SERVER, PREFIXES=p[len(H + "/test-prefix"):], TAG="snd" + c, SECS=str(secs)), capture_output=True, text=True).stdout
        for t in T: t.cancel()
        act(signal.SIGCONT, Q); n = f"{H}/logs/mksnd{c}_{l}_{seed}_1.bin"; hang = open(n + ".hang").read()[:600].replace("\n", " ") if os.path.exists(n + ".hang") else ""; print(f"{c:5} {r.strip()}{' HANG ' + hang if hang else ''}", flush=True)
reg(False); sound.stop()
