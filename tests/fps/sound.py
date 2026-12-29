#!/usr/bin/env python3
"""sound.py [start|stop|check]: a sound server of their own for the test games: one silent output, no hardware, your own sound settings are not used or changed (own runtime, config and state folder: logs/.snd).
Why: Wine asks every sound output at the start of a game and waits 30 s for each answer; one that never answers makes every test game hang before its first step.
slot.py starts it when it is not there; tools/run.sh uses it (PULSE_SERVER). The silent output runs in real time like a real one."""
import fcntl, os, signal, subprocess, sys, time
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D = H + "/logs/.snd"; SERVER = f"unix:{D}/pulse/native"
CONF = """context.properties = { core.daemon = true, core.name = pipewire-0, default.clock.rate = 48000, support.dbus = false }
context.spa-libs = { audio.convert.* = audioconvert/libspa-audioconvert, support.* = support/libspa-support }
context.modules = [
  { name = libpipewire-module-protocol-native } { name = libpipewire-module-metadata } { name = libpipewire-module-spa-node-factory } { name = libpipewire-module-client-node }
  { name = libpipewire-module-access } { name = libpipewire-module-adapter } { name = libpipewire-module-link-factory } { name = libpipewire-module-session-manager } { name = libpipewire-module-profiler }
]
context.objects = [
  { factory = spa-node-factory, args = { factory.name = support.node.driver, node.name = Dummy-Driver, node.group = pipewire.dummy, priority.driver = 20000 } }
  { factory = adapter, args = { factory.name = support.null-audio-sink, node.name = "mad2-silence", node.description = "silent output of the test games", media.class = "Audio/Sink", audio.position = [ FL FR ], object.linger = true, priority.session = 1000 } }
]
"""
def environ(p):      # of a process; also if its main thread is gone and others live on (a game that crashed at its end)
    b = open(f"/proc/{p}/environ", "rb").read()
    for t in [] if b else os.listdir(f"/proc/{p}/task"):
        if t != str(p):
            b = open(f"/proc/{p}/task/{t}/environ", "rb").read()
            if b: break
    return b
def ok():
    try: return b"mad2-silence" in subprocess.run(["pactl", "-s", SERVER, "list", "short", "sinks"], capture_output=True, timeout=3).stdout
    except subprocess.TimeoutExpired: return False
def stop():
    try: L = [int(x) for x in open(D + "/pids").read().split()]
    except OSError: return
    for p in L:
        try:
            if D.encode() in open(f"/proc/{p}/environ", "rb").read(): os.kill(p, signal.SIGTERM)      # only our own
        except OSError: pass
    os.remove(D + "/pids"); time.sleep(.5)
def start():
    os.makedirs(D + "/pulse", mode=0o700, exist_ok=True); os.chmod(D, 0o700)
    with open(D + "/lock", "w") as l:
        fcntl.flock(l, fcntl.LOCK_EX)
        if ok(): return True
        stop(); open(D + "/mad2.conf", "w").write(CONF); env = dict(os.environ, XDG_RUNTIME_DIR=D, PIPEWIRE_RUNTIME_DIR=D, PULSE_RUNTIME_PATH=D + "/pulse", XDG_CONFIG_HOME=D + "/config", XDG_STATE_HOME=D + "/state", DBUS_SESSION_BUS_ADDRESS="disabled:")
        for k in ("PULSE_SERVER", "PIPEWIRE_REMOTE", "MAD2RUN", "DISPLAY", "WAYLAND_DISPLAY"): env.pop(k, None)
        P = []
        for i, c in enumerate((["pipewire", "-c", D + "/mad2.conf"], ["wireplumber", "-p", "policy"], ["pipewire", "-c", "pipewire-pulse.conf"])):
            P.append(subprocess.Popen(c, env=env, stdin=subprocess.DEVNULL, stdout=open(f"{D}/{i}.log", "w"), stderr=subprocess.STDOUT, start_new_session=True).pid); open(D + "/pids", "w").write(" ".join(map(str, P))); time.sleep(.7)
        for _ in range(20):
            if ok(): return True
            time.sleep(.3)
        return False
if __name__ == "__main__":
    a = sys.argv[1] if len(sys.argv) > 1 else "check"
    print({"start": start, "stop": lambda: stop() or "stopped", "check": ok}[a]())
