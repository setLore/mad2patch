#!/usr/bin/env python3
"""prof.py NAME ...: where the time of a picture goes (NAME.bin.prof of the test build), median of the last seconds (SECS=8). Microseconds per picture; everything but "game" is the DLL's own"""
import os, sys, numpy as np
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); K = "blend remember game_draw back hold asked corner show wait spin game_tick objects moved pictures ticks calls us".split(); n = int(os.environ.get("SECS", 8))
print(f"{'':26} pict/s obj moved | blend (remember) back hold asked corner = own us/picture | game: draw tick show | wait spin")
for f in sys.argv[1:]:
    try: v = np.frombuffer(open(f"{H}/logs/{f}.bin.prof", "rb").read(), "<i4"); v = v[:len(v) // 17 * 17].reshape(-1, 17)[-n - 1:-1].astype(float); d = {k: v[:, i] for i, k in enumerate(K)}
    except OSError: print(f, "nothing"); continue
    p = np.maximum(d["pictures"], 1); m = {k: np.median(d[k] / p) / (1000 if i < 11 else 1) for i, k in enumerate(K)}; own = np.median(sum(d[k] for k in ("blend", "back", "hold", "asked", "corner")) / p) / 1000
    print(f"{f:26} {np.median(d['pictures'] / d['us'] * 1e6):6.0f} {m['objects']:4.0f} {m['moved']:4.0f} | {m['blend']:6.1f} ({m['remember']:5.1f}) {m['back']:5.1f} {m['hold']:5.1f} {m['asked']:4.1f} {m['corner']:5.1f} = {own:6.1f} | {m['game_draw']:6.0f} {m['game_tick']:5.0f} {m['show']:5.0f} | {m['wait']:5.0f} {m['spin']:5.0f}")
