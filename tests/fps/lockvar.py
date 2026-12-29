"""lockvar.py NAME RUN ...: when a value, reference or actor's state of that name changed in those runs (logs/RUN.bin.lock): (step, value)"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import locksteps as L
for r in sys.argv[2:]:
    S, T = L.load(r); o = []
    for t in sorted(T):
        x = T[t]
        if x[4] is None: continue
        x[4].done()
        for k, v in x[3]:
            key = x[4].keys[int(k) & 0xffffff]
            if key and key[1] == sys.argv[1] and not int(k) >> 24: o.append((t, key[2], L.text(key[0], x[4].where(int(v)) if key[0] == "ref" else int(v))))
    print(f"{r:40}", o[:14])
