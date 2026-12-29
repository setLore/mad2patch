#!/usr/bin/env python3
"""closegame.py SECONDS: (EXTRA= of run_test.py) closes the game's window after that time, as the X in its corner does, and says in logs/close-NAME.txt how long the game took to end"""
import ctypes as C, os, sys, time
X = C.CDLL("libX11.so.6"); W = C.c_ulong; X.XOpenDisplay.restype = C.c_void_p; X.XDefaultRootWindow.restype = W; X.XInternAtom.restype = W; time.sleep(float(sys.argv[1])); d = C.c_void_p(X.XOpenDisplay(None))
E = C.CFUNCTYPE(C.c_int, C.c_void_p, C.c_void_p)(lambda a, b: 0); X.XSetErrorHandler(E)
class Msg(C.Structure): _fields_ = [("type", C.c_int), ("serial", W), ("send", C.c_int), ("display", C.c_void_p), ("window", W), ("message", W), ("format", C.c_int), ("data", C.c_long * 5), ("pad", C.c_long * 24)]
def kids(w):
    r, p, k, n = W(), W(), C.POINTER(W)(), C.c_uint(); return [k[i] for i in range(n.value)] if X.XQueryTree(d, W(w), C.byref(r), C.byref(p), C.byref(k), C.byref(n)) else []
def wide(w):
    r, x, y, a, b, c, e = W(), C.c_int(), C.c_int(), C.c_uint(), C.c_uint(), C.c_uint(), C.c_uint(); X.XGetGeometry(d, W(w), C.byref(r), C.byref(x), C.byref(y), C.byref(a), C.byref(b), C.byref(c), C.byref(e)); return a.value
def name(w): s = C.c_char_p(); return s.value.decode(errors="replace") if X.XFetchName(d, W(w), C.byref(s)) and s.value else "?" if X.XGetWMName(d, W(w), (C.c_ulong * 4)()) else ""
def games():
    todo, hit = [X.XDefaultRootWindow(d)], []
    while todo:
        w = todo.pop(); todo += kids(w)
        if name(w) not in ("", "Steam") and wide(w) > 300: hit.append(w)      # the title is translated: any wide window but Steam's
    return hit
other = set()
def running():      # the game's own process only (not Proton's or the container's helpers, which have Mad2.exe on their command line too and may stay longer: other)
    r = []
    for p in os.listdir("/proc"):
        if not p.isdigit(): continue
        try:
            c = open(f"/proc/{p}/cmdline", "rb").read()
            if b"Mad2.exe" not in c: continue
            n = open(f"/proc/{p}/comm").read().strip(); st = open(f"/proc/{p}/stat").read().rsplit(")", 1)[1].split()[0]
            if os.environ["MAD2RUN"].encode() in open(f"/proc/{p}/environ", "rb").read() and st != "Z": r.append(p) if n.startswith("Mad2") else other.add(n)
        except PermissionError: other.add("unreadable: " + n)
        except OSError: pass      # it ended while being looked at
    return r
def safe(): return running()
g = games(); o = open(os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + f"/logs/close-{os.environ['MAD2RUN'].split('-')[1]}.txt", "w"); print("windows", len(g), "processes", len(safe()), file=o, flush=True)
for w in g:
    m = Msg(); m.type = 33; m.window = w; m.message = X.XInternAtom(d, b"WM_PROTOCOLS", 0); m.format = 32; m.data[0] = X.XInternAtom(d, b"WM_DELETE_WINDOW", 0); X.XSendEvent(d, W(w), 0, W(0), C.byref(m))
X.XFlush(d); t = time.monotonic()
while time.monotonic() - t < 8 and safe(): time.sleep(.1)
print("ended after %.1f s" % (time.monotonic() - t) if not safe() else "still running after 8 s", "| others seen:", ", ".join(sorted(other)), file=o, flush=True)
