#!/usr/bin/env python3
"""alttab.py OUT BACK [OUT BACK ...]: seconds from its start at which another window comes to the front and the game is brought back, as with Alt+Tab.
For run_test.py: EXTRA="python3 .../fps/alttab.py 15 19". Windows takes the graphics device away then; DXVK does the same with d3d9.deviceLossOnFocusLoss = True."""
import ctypes as C, subprocess, sys, time
X = C.CDLL("libX11.so.6"); W = C.c_ulong; X.XOpenDisplay.restype = C.c_void_p; X.XDefaultRootWindow.restype = W; X.XInternAtom.restype = W; d = C.c_void_p(X.XOpenDisplay(None)); root = X.XDefaultRootWindow(d)
E = C.CFUNCTYPE(C.c_int, C.c_void_p, C.c_void_p)(lambda a, b: 0); X.XSetErrorHandler(E)
class Msg(C.Structure): _fields_ = [("type", C.c_int), ("serial", W), ("send", C.c_int), ("display", C.c_void_p), ("window", W), ("message", W), ("format", C.c_int), ("data", C.c_long * 5), ("pad", C.c_long * 24)]
def kids(w):
    r, p, k, n = W(), W(), C.POINTER(W)(), C.c_uint(); return [k[i] for i in range(n.value)] if X.XQueryTree(d, W(w), C.byref(r), C.byref(p), C.byref(k), C.byref(n)) else []
def name(w): s = C.c_char_p(); return s.value.decode(errors="replace") if X.XFetchName(d, W(w), C.byref(s)) and s.value else ""
def game():
    todo, hit = [root], []
    while todo:
        w = todo.pop(); todo += kids(w)
        if any(q in name(w).lower() for q in ("madagas", "мадагаскар")): hit.append(w)
    return hit
def activate(w):
    m = Msg(type=33, window=w, message=X.XInternAtom(d, b"_NET_ACTIVE_WINDOW", 0), format=32); m.data[0] = 2; X.XSendEvent(d, W(root), 0, C.c_long(0x180000), C.byref(m)); X.XFlush(d)
t0 = time.monotonic(); t = [float(x) for x in sys.argv[1:]]; until = lambda s: time.sleep(max(0, t0 + s - time.monotonic())); found = []
for out, back in zip(t[::2], t[1::2]):
    until(out); found = game() or found; other = subprocess.Popen(["xmessage", "-center", "something else"]); print("out", found, flush=True)
    until(back); found = game() or found; print("back", found, flush=True); [activate(w) for w in found]; time.sleep(.5); other.kill(); time.sleep(.3); [activate(w) for w in found]
