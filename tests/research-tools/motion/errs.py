"""errs.py LEVEL...: MAD2ERR: how far bones stand off half way between two steps, as shipped (pose of the last step) and with the pose blended; the worst steps"""
import sys, numpy as np
H = "."; B = 0xffffffff
for l in sys.argv[1:]:
    a = np.fromfile(f"{H}/logs/motion_err_{l}.bin.err", "<i4"); a = a[:len(a) // 10 * 10].reshape(-1, 10); no = a[a[:, 1] == 0]; a = a[a[:, 1] != 0]
    if not len(a): print(l, "nothing", len(no)); continue
    tele = a[:, 7] > 250; print(f"{l}: {tele.sum()} put somewhere else (of these {np.sum(a[tele, 9] == 0)} neither pose cut nor jump)"); trans = (a[:, 5] > 40) & (a[:, 6] > 40) & (a[:, 7] < (a[:, 5] + a[:, 6]) // 4); print("   movement handed from the pose to the matrix:", trans.sum(), [tuple(map(int, x[[0, 2, 3, 4, 5, 6, 7, 8, 9]])) for x in a[trans][:8]])
    a = a[~tele]; q = lambda x: "/".join(f"{np.percentile(x, p):.0f}" for p in (50, 90, 99, 99.9, 100))
    print(f"{l:18} {len(a)} figure-steps, {len(np.unique(a[:, 1]))} figures, no owner {len(no)} | off in mm (50/90/99/99.9/100 %): shipped {q(a[:, 4])}, blended {q(a[:, 3])} | cuts {np.sum(a[:, 9] & 1)}, jumps of the matrix {np.sum(a[:, 9] > 1)}, both {np.sum(a[:, 9] == 3)}")
    w = a[np.argsort(-a[:, 3])][:int(__import__('os').environ.get('TOP', 6))]
    for x in w: print(f"      step {x[0]:5} {int(x[1]) & B:x} n{x[2]:3} off {x[3]:5} mm (shipped {x[4]:5}) | bones moved {x[5]} cm in the model, matrix {x[6]} cm, in the world {x[7]} cm, turned>60: {x[8]}%, {['', 'pose cut', 'matrix jumped', 'both'][x[9]]}")
