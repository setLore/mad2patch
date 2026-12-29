#!/usr/bin/env python3
"""Pictures of the game's window only: grab.py OUT.png [title part]. Lists the windows if there is none."""
import ctypes as C, subprocess, sys
X = C.CDLL("libX11.so.6"); X.XOpenDisplay.restype = C.c_void_p; d = C.c_void_p(X.XOpenDisplay(None)); W = C.c_ulong
X.XDefaultRootWindow.restype = W; X.XSetErrorHandler(C.CFUNCTYPE(C.c_int, C.c_void_p, C.c_void_p)(0) if 0 else None)
def kids(w):
    r, p, k, n = W(), W(), C.POINTER(W)(), C.c_uint()
    return [k[i] for i in range(n.value)] if X.XQueryTree(d, W(w), C.byref(r), C.byref(p), C.byref(k), C.byref(n)) else []
def name(w):
    s = C.c_char_p(); return s.value.decode(errors="replace") if X.XFetchName(d, W(w), C.byref(s)) and s.value else "?" if X.XGetWMName(d, W(w), (C.c_ulong * 4)()) else ""
def size(w):
    r, x, y, a, b, c, e = W(), C.c_int(), C.c_int(), C.c_uint(), C.c_uint(), C.c_uint(), C.c_uint()
    X.XGetGeometry(d, W(w), C.byref(r), C.byref(x), C.byref(y), C.byref(a), C.byref(b), C.byref(c), C.byref(e)); return a.value, b.value
todo, seen = [X.XDefaultRootWindow(d)], []
while todo:
    w = todo.pop(); todo += kids(w); n = name(w)
    if n: seen.append((w, n, size(w)))
t = sys.argv[2].lower() if len(sys.argv) > 2 else ""      # the title is translated (Madagaskar 2 ...; Russian: not plain text): any window but Steam's
hit = [s for s in seen if t in s[1].lower() and s[1] != "Steam" and s[2][0] > 300]
if not hit: sys.exit(f"no window; there are {[(n, s) for _, n, s in seen if s[0] > 300]}")
w, n, s = max(hit, key=lambda s: s[2]); print(n, s)
secs = __import__("os").environ.get("SECS")      # SECS=n: a film of n seconds, 60 pictures a second
subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "x11grab", "-framerate", "60", "-window_id", str(w), "-i", __import__("os").environ["DISPLAY"]] + (["-t", secs, "-vf", "scale=320:180", "-c:v", "libx264", "-preset", "ultrafast", "-qp", "10"] if secs else ["-frames:v", "1"]) + [sys.argv[1]], check=True, stdin=subprocess.DEVNULL)
