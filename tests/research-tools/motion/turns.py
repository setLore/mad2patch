"""turns.py LEVEL...: statistics of MAD2TURN: how many figure-steps have bones that turn or move far, and which look like cuts"""
import sys, numpy as np
H = "."; T = []
for l in sys.argv[1:]:
    a = np.fromfile(f"{H}/logs/motion_turn_{l}.bin.turn", "<i4"); a = a[:len(a) // 10 * 10].reshape(-1, 10)
    if not len(a): print(l, "nothing"); continue
    n = a[:, 2]; big = a[:, 4] > 0; f = a[:, 4] / n; T.append(a)
    print(f"{l:26} figure-steps {len(a):6}  most degrees: >30 {np.mean(a[:, 8] > 30) * 100:5.2f}%  >60 {np.mean(a[:, 8] > 60) * 100:5.2f}%  >90 {np.mean(a[:, 8] > 90) * 100:5.2f}% | moved >0.25 m {np.mean(a[:, 6] > 0) * 100:5.2f}%  >1 m {np.mean(a[:, 7] > 0) * 100:5.2f}% | with >60: a quarter of the bones or more {np.sum(big & (f >= .25))}, fewer {np.sum(big & (f < .25))}")
a = np.vstack(T); n = a[:, 2]; f = a[:, 4] / n
print("all:", len(a), "| share of bones turned >60 (of those with any):", np.histogram(f[a[:, 4] > 0], [0, .05, .1, .15, .2, .25, .3, .4, .5, .75, 1.01])[0])
g = a[:, 6] / n; print("share of bones moved >0.25 m (of those with any):", np.histogram(g[a[:, 6] > 0], [0, .05, .1, .15, .2, .25, .3, .4, .5, .75, 1.01])[0])
