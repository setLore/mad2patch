#!/usr/bin/env python3
"""slot.py [--both] [--dll=FILE] [--ini=TEXT] [--as=WHO] [--max=SECONDS] COMMAND ...: runs COMMAND with one of the two places for a test game (--both: with both). Every test game goes through here: more than two at once can overload the PC.
Waits its turn (first come, first served), then puts FILE (default fps/test/mad2patch.dll, the test build) into that place's copy of the game, puts the prefix right (Config.xml, language) and sets for COMMAND:
PREFIX, PREFIXES (for lockrun.py, monkey.py, exits.py, tour.py), GAME, MAD2SLOT. One place = one game at a time, two = test-prefix and test-prefix-c side by side (what the shell scripts boosts.sh, menus.sh, lowtest.sh, win.sh ... need).
The games play into a silent sound server of their own (sound.py), so nothing on the PC's own sound can stop them. Ends COMMAND after --max seconds (900) and kills what is left of its game. Who had a place when: logs/slots.log"""
import fcntl, os, shutil, signal, subprocess, sys, time; sys.dont_write_bytecode = True; import sound
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); A = sys.argv[1:]; o = {}
while A and A[0].startswith("--"): k, _, v = A.pop(0)[2:].partition("="); o[k] = v
if not A: sys.exit(__doc__)
if os.environ.get("MAD2SLOT"): sys.exit(subprocess.run(A).returncode)      # already inside one
PRE, HOOK = ("", "-c"), ("test-hook", "test-hook-c"); dll = os.path.abspath(o.get("dll") or H + "/fps/test/mad2patch.dll"); who = o.get("as") or os.environ.get("WHO", "?"); most = float(o.get("max", 900)); os.path.getsize(dll)
def left(ks):      # games of an earlier command that was killed before it could clean up
    n = 0
    for p in os.listdir("/proc"):
        if not p.isdigit() or int(p) in (os.getpid(), os.getppid()): continue
        try: e = sound.environ(p).split(b"\0")
        except OSError: continue
        s = next((x[9:].decode() for x in e if x.startswith(b"MAD2SLOT=")), "")
        if s and any(c in s for c in ks):      # the games, and the scripts around them (one that stayed behind keeps the lock of its prefix)
            try: os.kill(int(p), signal.SIGKILL); n += 1
            except OSError: pass
    return n
t0 = time.time(); turn = open(H + "/logs/.queue", "a"); fcntl.flock(turn, fcntl.LOCK_EX); mine = {}      # the head of the queue holds this while it waits for a place
while len(mine) < (2 if "both" in o else 1):
    for k in (0, 1):
        if k in mine: continue
        f = open(f"{H}/logs/.slot{k}", "a")
        try: fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB); mine[k] = f
        except OSError: f.close()
        if len(mine) == (2 if "both" in o else 1): break
    else: time.sleep(.5)
turn.close(); t1 = time.time(); ks = "".join(map(str, sorted(mine))); left(ks)
for k in mine:
    g = f"{H}/{HOOK[k]}/rtplugins/"; shutil.copy(dll, g + "mad2patch.dll")
    if os.path.exists(g + "mad2patch.ini"): os.remove(g + "mad2patch.ini")
    if o.get("ini"): open(g + "mad2patch.ini", "w").write("[mad2patch]\n" + o["ini"].replace(";", "\n") + "\n")
    p = f"{H}/test-prefix{PRE[k]}"; r = p + "/pfx/user.reg"; b = open(r, "rb").read()
    if b'"Audio"=""\n' in b: open(r, "wb").write(b.replace(b'"Audio"=""\n', b""))      # left over from snd.py (no sound device)
    shutil.copy(H + "/fps/test-Config.xml", p + "/pfx/drive_c/users/steamuser/AppData/Local/Activision/Madagascar 2/Config.xml"); subprocess.run([sys.executable, H + "/tools/setlang.py", p, ""], stdout=subprocess.DEVNULL)
if not sound.start(): print("slot.py: no sound server for the tests (logs/.snd/*.log); the game may hang at its start", file=sys.stderr)
env = dict(os.environ, PULSE_SERVER=sound.SERVER, MAD2SLOT=ks, PREFIXES=",".join(PRE[k] for k in sorted(mine)), PREFIX=f"{H}/test-prefix{PRE[min(mine)]}", GAME=f"{H}/{HOOK[min(mine)]}")
c = subprocess.Popen(A, env=env, start_new_session=True); r = None
def end(*a): raise KeyboardInterrupt
signal.signal(signal.SIGTERM, end)
try: r = c.wait(most)
except subprocess.TimeoutExpired: print(f"slot.py: ended after {most:.0f} s (--max=)", file=sys.stderr)
except KeyboardInterrupt: pass
finally:
    signal.signal(signal.SIGTERM, signal.SIG_IGN); signal.signal(signal.SIGINT, signal.SIG_IGN)
    if r is None:
        try: os.killpg(c.pid, signal.SIGTERM); c.wait(3)
        except (OSError, subprocess.TimeoutExpired): pass
        try: os.killpg(c.pid, signal.SIGKILL)
        except OSError: pass
    n = left(ks); open(H + "/logs/slots.log", "a").write(f"{time.strftime('%H:%M:%S', time.localtime(t1))} place {ks:2} {who:10} waited {t1 - t0:4.0f} s, had it {time.time() - t1:4.0f} s, result {r}{f', {n} left over' if n else ''}: {' '.join(A)[:150]}\n")
sys.exit(1 if r is None else r)
