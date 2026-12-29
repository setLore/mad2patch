"""strips.py sheet NAME OUT.png [COLS] : contact sheet of logs/motion_NAME.bin.pics (small pictures with their step)
strips.py list NAME: steps in .bin.full | strips.py crop NAME STEP[,STEP..] X Y W H ZOOM OUT.png: the pictures of those steps, cut out and enlarged, one row per step
strips.py jumps NAME X Y W H: mean change from each picture to the next in that part (a step's first picture is marked *)"""
import os, sys, numpy as np; from PIL import Image, ImageDraw
H = "."; c, n = sys.argv[1:3]; A = sys.argv[3:]
def full(n):
    f = f"{H}/logs/motion_{n}.bin.full"; h = np.fromfile(f, "<u4", 4); w, hh = int(h[2]), int(h[3]); R = np.dtype([("h", "<u4", (4,)), ("px", "u1", (hh, w, 4))]); return np.memmap(f, R, "r", shape=(os.path.getsize(f) // R.itemsize,))
if c == "sheet":
    R = np.dtype([("step", "<u4"), ("nth", "<u4"), ("px", "u1", (144, 256, 4))]); f = f"{H}/logs/motion_{n}.bin.pics"; a = np.memmap(f, R, "r", shape=(os.path.getsize(f) // R.itemsize,)); s = {}
    for i in range(len(a)): s.setdefault(int(a["step"][i]), i)
    k = [x for x in sorted(s)]; k = [x for j, x in enumerate(k) if j == 0 or x - k[j - 1] > 2]; C = int(A[1]) if len(A) > 1 else 6; o = Image.new("RGB", (256 * C, 156 * ((len(k) + C - 1) // C)))
    for j, x in enumerate(k): o.paste(Image.fromarray(np.ascontiguousarray(a["px"][s[x]][..., 2::-1])), (j % C * 256, j // C * 156 + 12)); ImageDraw.Draw(o).text((j % C * 256 + 2, j // C * 156), str(x), fill="white")
    o.save(A[0]); print(o.size, len(k))
elif c == "list":
    a = full(n); print(a["px"].shape, [tuple(map(int, x[:2])) for x in a["h"]][:200])
elif c == "crop":
    a = full(n); st = [int(x) for x in A[0].split(",")]; x, y, w, h, z = map(int, A[1:6]); rows = []
    for s in st:
        r = [np.asarray(Image.fromarray(np.ascontiguousarray(a["px"][i][y:y + h, x:x + w, 2::-1])).resize((w * z, h * z), 0)) for i in range(len(a)) if a["h"][i][0] == s]; rows.append(np.hstack([np.pad(p, ((0, 4), (0, 4), (0, 0))) for p in r]))
    m = max(r.shape[1] for r in rows); o = np.vstack([np.pad(r, ((0, 0), (0, m - r.shape[1]), (0, 0))) for r in rows]); Image.fromarray(o).save(A[6]); print(o.shape)
elif c == "jumps":
    a = full(n); x, y, w, h = map(int, A[:4]); p = None; o = []
    for i in range(len(a)):
        q = a["px"][i][y:y + h, x:x + w, :3].astype(int); s, k = map(int, a["h"][i][:2])
        if p is not None: o.append(f"{s}{'*' if k == 0 else '.' + str(k)}: {np.abs(q - p).mean():.2f}")
        p = q
    print("  ".join(o))
