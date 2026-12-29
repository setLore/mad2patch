"""film.py LEVEL OUT.png [HOW_MANY]: all pictures of both films (poses blended or not) are the same but for the figures. Shows the pictures in which they differ most, in pairs (left without, right with blending), and says
how many pictures there are, how often they differ, and whether they are the same in the last picture of a step (there nothing is blended)"""
import numpy as np, os, sys; from PIL import Image, ImageDraw
H = "."; l, out = sys.argv[1:3]; K = int(sys.argv[3]) if len(sys.argv) > 3 else 24; R = np.dtype([("step", "<u4"), ("nth", "<u4"), ("px", "u1", (144, 256, 4))])
def load(m): f = f"{H}/logs/motion_film{m}_{l}.bin.pics"; return np.memmap(f, R, "r", shape=(os.path.getsize(f) // R.itemsize,))
a, b = load(0), load(1); I = {(int(s), int(n)): i for i, (s, n) in enumerate(zip(b["step"], b["nth"]))}; P = []
for i in range(len(a)):
    k = (int(a["step"][i]), int(a["nth"][i])); j = I.get(k)
    if j is None: continue
    d = np.abs(a["px"][i][..., :3].astype(np.int16) - b["px"][j][..., :3]).max(2); P.append((k, i, j, float((d > 24).mean() * 100)))
v = np.array([p[3] for p in P]); nth = np.array([p[0][1] for p in P]); print(f"{l}: {len(P)} pictures, steps {P[0][0][0]}-{P[-1][0][0]}; differing points (of 100) by number of the picture in its step: " + ", ".join(f"{n}: mean {v[nth == n].mean():.2f} most {v[nth == n].max():.1f}" for n in range(min(4, nth.max() + 1))))
o, used = [], []
for x in np.argsort(-v):
    if any(abs(P[x][0][0] - u) < 4 for u in used): continue
    used.append(P[x][0][0]); (s, n), i, j, w = P[x]; im = Image.fromarray(np.hstack([np.ascontiguousarray(a["px"][i][..., 2::-1]), np.ascontiguousarray(b["px"][j][..., 2::-1])])); ImageDraw.Draw(im).text((3, 1), f"{s}.{n} {w:.1f}%", fill="yellow"); o.append(np.asarray(im))
    if len(o) == K: break
C = 3; o += [np.zeros_like(o[0])] * (-len(o) % C); Image.fromarray(np.vstack([np.hstack(o[i:i + C]) for i in range(0, len(o), C)])).save(out)
