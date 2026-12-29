#!/usr/bin/env python3
"""watch.py OUT SECONDS: (run_test.py's EXTRA) writes every change of the game's save state (ScriptInfoLib: _saveGameMirror 0xa2784, _saveSlot 0xa2778, folder 0xa2958, item under way 0xa2a60) with the time. Reads the process's memory, changes nothing"""
import os, struct, sys, time; sys.dont_write_bytecode = True; sys.path.insert(0, "./fps"); import sound
N = "inactive|load|save|active|complete|device not found|invalid path|too many open files|bad param|out of memory|disk full|door open|read error|write error|already in use|end of file|device not initialized|media unformatted|media corrupt|general error|not login|change storage device|force changing storage device|delete a saved slot|storage devices changed|check storage space|low storage space|low file nodes|show delete UI|exit game|force login".split("|")
out = open(sys.argv[1], "w", buffering=1); t0 = time.monotonic(); end = t0 + float(sys.argv[2]); tag = os.environ["MAD2RUN"].encode(); pid = 0; mem = None; was = None
def find():
    for p in os.listdir("/proc"):
        if p.isdigit():
            try:
                if open(f"/proc/{p}/comm").read().startswith("Mad2") and tag in sound.environ(p):
                    b = [int(l.split("-")[0], 16) for l in open(f"/proc/{p}/maps") if l.rstrip().lower().endswith("scriptinfolib.dll")]
                    if b: return int(p), min(b)
            except OSError: pass
    return 0, 0
def rd(a, n):
    try: mem.seek(a); return mem.read(n)
    except (OSError, ValueError): return b""
while time.monotonic() < end:
    if not pid:
        pid, base = find()
        if pid: mem = open(f"/proc/{pid}/mem", "rb", 0); print(f"{time.monotonic() - t0:7.2f} pid {pid} base {base:#x}", file=out)
        else: time.sleep(.2); continue
    s, q = rd(base + 0xa2784, 4), rd(base + 0xa2778, 4)
    if len(s) < 4 or len(q) < 4:
        if not os.path.exists(f"/proc/{pid}"): print(f"{time.monotonic() - t0:7.2f} the game is gone", file=out); break
        time.sleep(.05); continue
    s, q = struct.unpack("<I", s)[0], struct.unpack("<I", q)[0]; it = struct.unpack("<I", rd(base + 0xa2a60, 4) or b"\0\0\0\0")[0]; k = rd(it + 0x20, 4) if it else b""; path = rd(base + 0xa2958, 260).split(b"\0")[0]
    now = (s, q, path)
    if now != was: print(f"{time.monotonic() - t0:7.2f} state {s} {N[s] if s < len(N) else '?'}, slot {q}{', item type/status ' + str((k[0], k[3])) if len(k) == 4 else ''}{', folder ' + repr(path) if was is None or path != was[2] else ''}", file=out); was = now
    time.sleep(.004)
