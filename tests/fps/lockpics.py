"""lockpics.py A B [OUT.png]: the pictures of two runs with MAD2PICS (logs/A.bin.pics) at the same steps. Says how many look different (six blocks of 16 x 16 points off by more than 14 of 255 on average; fewer = a few leaves or sparks, random), OUT: the worst ones side by side: A, B, difference.
Levels are matched as in locksteps.py: by the steps since each level's start (from the .lock file)"""
import os, sys; import numpy as np; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import locksteps
H = locksteps.H; W, HH = 256, 144; R = np.dtype([("step", "<u4"), ("nth", "<u4"), ("px", "u1", (HH, W, 4))])
def load(n):
    f = f"{H}/logs/{n}.bin.pics"; a = np.memmap(f, R, "r", shape=(os.path.getsize(f) // R.itemsize,)); S = [x[0] for x in locksteps.load(n)[0]]; o = {}
    for i, s in enumerate(a["step"]):
        l = max((j for j, x in enumerate(S) if x <= s), default=0); o.setdefault((l, int(s) - S[l]), []).append((int(a["nth"][i]), i))
    return a, o
def compare(a, b, out=None, limit=14):
    (A, pa), (B, pb) = load(a), load(b); D = []
    for k in sorted(pa.keys() & pb.keys()):
        x = A["px"][pa[k][0][1]][..., :3].astype(np.int16)
        for nth, i in pb[k]:
            y = B["px"][i][..., :3].astype(np.int16); d = np.abs(x - y).max(2); bl = np.sort(d.reshape(HH // 16, 16, W // 16, 16).mean((1, 3)).ravel())[::-1]; D.append((float(bl[5]), float(d.mean()), k, nth, pa[k][0][1], i))
    bad = [x for x in D if x[0] > limit]; worst = sorted(D, reverse=True)
    if out and worst:
        from PIL import Image
        rows = [np.hstack([A["px"][x[4]][..., 2::-1], B["px"][x[5]][..., 2::-1], np.abs(A["px"][x[4]][..., 2::-1].astype(int) - B["px"][x[5]][..., 2::-1]).clip(0, 255).astype("u1")]) for x in worst[:6]]; Image.fromarray(np.vstack(rows)).save(out)
    return len(D), bad, worst[:6]
if __name__ == "__main__":
    n, bad, w = compare(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None); print(f"{n} pictures, {len(bad)} look different; worst (block, mean, (level, step), nth):", [(round(x[0]), round(x[1], 1), x[2], x[3]) for x in w], "first:", min((x[2] for x in bad), default=None))
