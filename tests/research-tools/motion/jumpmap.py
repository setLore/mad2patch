"""jumpmap.py NAME OUT.png: for every range of steps in logs/motion_NAME.bin.full: a picture, and beside it where the picture changes more from step to step than from picture to picture within a step
(= what still moves only 60 times a second): brightness = extra change, mean of 16x16 pixels (0..21 of 255), red = in the first pictures of steps. Prints the sums per range."""
import numpy as np, os, sys; from PIL import Image, ImageDraw
H = "."; n, out = sys.argv[1:3]; f = f"{H}/logs/motion_{n}.bin.full"; h = np.fromfile(f, "<u4", 4); w, hh = int(h[2]), int(h[3])
a = np.memmap(f, np.dtype([("h", "<u4", (4,)), ("px", "u1", (hh, w, 4))]), "r"); s = a["h"][:, 0].astype(int); k = a["h"][:, 1].astype(int); cut = [0] + [i for i in range(1, len(a)) if s[i] > s[i - 1] + 1] + [len(a)]; rows = []
for b, e in zip(cut, cut[1:]):
    g = [a["px"][i][:, :, :3].astype(np.int16) for i in range(b, e)]; first, rest = [], []
    for i in range(1, len(g)): (first if k[b + i] == 0 else rest).append(np.abs(g[i] - g[i - 1]).mean(2))
    if not first or not rest: continue
    d = np.mean(first, 0) - np.mean(rest, 0); q = lambda x: np.asarray(Image.fromarray(x).resize((w // 2, hh // 2), 2)); B = 16; bl = d[:hh // B * B, :w // B * B].reshape(hh // B, B, w // B, B).mean((1, 3)); d = np.kron(bl, np.ones((B, B))); m = q(np.clip(d * 12, 0, 255).astype("u1")); p = q(np.ascontiguousarray(a["px"][b][:, :, 2::-1]))
    im = Image.fromarray(np.hstack([p, np.dstack([m, m // 2, m // 4])])); ImageDraw.Draw(im).text((4, 2), f"steps {s[b]}-{s[e - 1]}", fill="white"); rows.append(np.asarray(im)); print(f"steps {s[b]}-{s[e-1]}: change to the first picture of a step {np.mean(first):.2f}, within {np.mean(rest):.2f}; blocks with more than 3 extra: {np.mean(bl > 3) * 100:.2f}%")
if rows: Image.fromarray(np.vstack(rows)).save(out)
