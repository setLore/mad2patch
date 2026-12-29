"""lockrnd.py A B: who asked for random numbers in the first step where two runs (MAD2RND=from:to) did not ask for the same"""
import collections, os, sys; import numpy as np; H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
M = "ScriptInfoLib ActorRTLib ParticleRTLib SoundRTLib ActorInfoLib ParticleInfoLib ViewerCommonLib SpriteRTLib PlacementRTLib igInsight ModelRTLib ViewportRTLib LightRTLib".split()
def load(n):
    a = np.fromfile(f"{H}/logs/{n}.bin.rnd", "<u4").reshape(-1, 8); o = collections.defaultdict(list)
    for r in a: o[int(r[0])].append(" ".join(f"{M[x >> 24]}:{x & 0xffffff:x}" for x in map(int, r[1:]) if x))
    return o
A, B = load(sys.argv[1]), load(sys.argv[2]); k = 0
for t in sorted(A.keys() & B.keys()):
    x, y = collections.Counter(A[t]), collections.Counter(B[t])
    if x != y:
        print("step", t, "only in", sys.argv[1], dict(x - y), "\n   only in", sys.argv[2], dict(y - x)); k += 1
        if k > 4: break
