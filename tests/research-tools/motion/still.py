"""still.py LEVEL OUT.png X Y W H: with a still camera: films logs/motion_sh0_LEVEL (poses as shipped) and sh1 (blended): which points change at the first picture of a step (red) and inside a step (green; both = yellow)"""
import numpy as np, os, sys; from PIL import Image
H = "."; l, out = sys.argv[1:3]; X, Y, W, HH = map(int, sys.argv[3:7]); rows = []
for m in (0, 1):
    f = f"{H}/logs/motion_sh{m}_{l}.bin.full"; h = np.fromfile(f, "<u4", 4); w, hh = int(h[2]), int(h[3]); a = np.memmap(f, np.dtype([("h", "<u4", (4,)), ("px", "u1", (hh, w, 4))]), "r"); F, R = [], []
    for i in range(1, len(a)): (F if a["h"][i][1] == 0 else R).append(np.abs(a["px"][i][:, :, :3].astype(np.int16) - a["px"][i - 1][:, :, :3]).max(2) > 6)
    F, R = np.mean(F, 0), np.mean(R, 0); print(("shipped" if m == 0 else "blended"), len(a), "pictures; points changing at a step %.3f %%, inside a step %.3f %%" % (F.mean() * 100, R.mean() * 100))
    q = lambda x: np.clip(x * 765, 0, 255).astype("u1"); im = np.ascontiguousarray(a["px"][0][:, :, 2::-1]); rows.append(np.hstack([im, np.dstack([q(F), q(R), np.zeros((hh, w), "u1")])[:, :]]).reshape(hh, 2 * w, 3)); rows[-1] = np.hstack([rows[-1][Y:Y + HH, X:X + W], rows[-1][Y:Y + HH, w + X:w + X + W]])
Image.fromarray(np.vstack(rows)).save(out)
