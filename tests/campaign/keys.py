#!/usr/bin/env python3
"""keys.py "SECOND:KEY SECOND:KEY ...": presses keys (X names: Return Escape Down Up space) for 0.12 s in the hidden game's window (KeyPress events sent to it; XTest would need a permission from KWin). For run_test.py's EXTRA, also without any DLL in the game"""
import ctypes as C, sys, time
X = C.CDLL("libX11.so.6"); W = C.c_ulong; X.XOpenDisplay.restype = C.c_void_p; X.XStringToKeysym.restype = W; X.XKeysymToKeycode.restype = C.c_ubyte; X.XDefaultRootWindow.restype = W; t0 = time.monotonic(); d = None
E = C.CFUNCTYPE(C.c_int, C.c_void_p, C.c_void_p)(lambda a, b: 0); X.XSetErrorHandler(E)
class Key(C.Structure): _fields_ = [("type", C.c_int), ("serial", W), ("send", C.c_int), ("display", C.c_void_p), ("window", W), ("root", W), ("sub", W), ("time", W), ("x", C.c_int), ("y", C.c_int), ("xr", C.c_int), ("yr", C.c_int), ("state", C.c_uint), ("code", C.c_uint), ("same", C.c_int), ("pad", C.c_long * 24)]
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
def send(kind, w, c): e = Key(type=kind, window=w, root=X.XDefaultRootWindow(d), code=c, same=1, time=int(time.monotonic() * 1000) & 0xffffffff); X.XSendEvent(d, W(w), 1, C.c_long(kind - 1), C.byref(e)); X.XFlush(d)
for x in sys.argv[1].split():
    s, k = x.split(":"); time.sleep(max(0, t0 + float(s) - time.monotonic())); d = d or C.c_void_p(X.XOpenDisplay(None)); c = X.XKeysymToKeycode(d, W(X.XStringToKeysym(k.encode()))); g = games()
    for w in g: send(2, w, c)
    time.sleep(.12)
    for w in g: send(3, w, c)
    print(round(time.monotonic() - t0, 1), k, c, len(g), flush=True)
