#!/usr/bin/env python3
"""d3d.py NAME [FROM TO]: calls of the Direct3D device per picture (logs/NAME.bin.d3d, MAD2D3D=1), seconds FROM..TO (default: the last 5)"""
import sys, struct, numpy as np; sys.path.insert(0, "./swarm/speed"); sys.dont_write_bytecode = True; from samples import METH, H
D = "PRIMS VERTS VB_DISCARD VB_NOOVER VB_PLAIN VB_READ IB_DISCARD IB_NOOVER IB_PLAIN TEXLOCK VCONST VCONST_SAME PCONST PCONST_SAME VB_BYTES VB_PLAIN_ns VB_ns PRESENT_ns DRAW_SMALL SURFLOCK VB_CREATE XFORM_SAME".split()
a = np.frombuffer(open(f"{H}/logs/{sys.argv[1]}.bin.d3d", "rb").read(), "<u4"); a = a[:len(a) // 273 * 273].reshape(-1, 273).astype(float); a = a[int(sys.argv[2]):int(sys.argv[3])] if len(sys.argv) > 3 else a[-6:-1]
p = a[:, 1].sum(); print(f"{sys.argv[1]}: {p / a[:, 0].sum() * 1e6:.0f} pictures/s; per picture: " + ", ".join(f"{D[i]} {a[:, 241 + i].sum() / p:.0f}" for i in range(len(D)) if a[:, 241 + i].any()))
c, r = a[:, 3:122].sum(0) / p, a[:, 122:241].sum(0) / p; print(f"all calls {c.sum():.0f}: " + ", ".join(f"{METH[i]} {c[i]:.1f}" + (f" ({r[i]:.1f} for nothing)" if r[i] >= .05 else "") for i in np.argsort(-c) if c[i] >= .05))
