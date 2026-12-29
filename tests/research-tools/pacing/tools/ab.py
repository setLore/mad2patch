#!/usr/bin/env python3
"""ab.py NAME ... [FROM=s]: runs with MAD2AHEAD=9: seconds without a mark (0), with the mark before Present (1), after it (2), by turns. Time per picture in each second (its first 0.15 s left out), every 1 and 2 against the mean of the 0s beside it"""
import sys, numpy as np; sys.dont_write_bytecode = True; sys.path.insert(0, __file__.rsplit("/", 1)[0]); import pace
o = dict(x.split("=") for x in sys.argv[1:] if "=" in x)
for n in (x for x in sys.argv[1:] if "=" not in x):
    r, hz = pace.load(n); b = r["begin"]; done = pace.card_time(r, hz); s = np.floor(b).astype(int); d = np.r_[np.diff(b), np.nan]; ok = (b - s > .15) & (b - s < .97) & (d < .05) & (b > b[0] + float(o.get("FROM", 9)))
    t = {k: np.mean(d[ok & (s == k)]) * 1e3 for k in np.unique(s[ok]) if (ok & (s == k)).sum() > 20}; dr = {k: np.mean((r["given"] - r["ticked"])[ok & (s == k)]) * 1e3 for k in t}; lag = {k: np.nanmedian((done - b)[ok & (s == k)]) * 1e3 for k in t}
    print(f"{n}: {len(t)} s, {b[-1] - b[0]:.0f} s in all")
    for w in (0, 1, 2):
        ks = [k for k in t if k % 3 == w]; v = np.array([t[k] for k in ks]); print(f"   way {w}: {1e3 / v.mean():7.1f} pictures/s, {v.mean():.4f} ms a picture; drawing {np.mean([dr[k] for k in ks]):.3f} ms; begin > card done {np.mean([lag[k] for k in ks]):6.2f} ms", end="")
        if w:
            p = [t[k] - np.interp(k, *zip(*[(j, t[j]) for j in (k - 1, k - 2, k + 1, k + 2) if j in t and j % 3 == 0])) for k in ks if any(j in t and j % 3 == 0 for j in (k - 1, k - 2, k + 1, k + 2))]; p = np.array(p); print(f" | against way 0: {p.mean():+.4f} ms ± {p.std(ddof=1) / len(p) ** .5:.4f} a picture ({p.mean() / np.mean([t[k] for k in t if k % 3 == 0]) * 100:+.1f} %), n = {len(p)}", end="")
        print()
