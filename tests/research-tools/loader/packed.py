#!/usr/bin/env python3
"""packed.py FOLDER ...: which kinds of files inside the game's archives are packed (go through the archives' list of work) and which are not"""
import os, sys, collections
sys.path.insert(0, './tools'); import iga
c = collections.Counter(); w = {}
for root in sys.argv[1:]:
    for d, _, fs in os.walk(root):
        for f in fs:
            if not f.lower().endswith(('.bld', '.arc', '.iga', '.pak')): continue
            try: a = iga.Iga(os.path.join(d, f))
            except Exception as e: print('??', f, e); continue
            for (at, size, mode), n in zip(a.d, a.names):
                k = (f.lower().rsplit('.', 1)[-1], n.lower().rsplit('.', 1)[-1], 'plain' if mode == 0xffffffff else 'PACKED'); c[k] += 1; w.setdefault(k, (f, n, size))
for k, n in sorted(c.items()): print(n, *k, w[k])
