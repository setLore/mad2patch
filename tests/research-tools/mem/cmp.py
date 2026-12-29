#!/usr/bin/env python3
"""cmp.py A B: two rounds of play.py/playall.sh (logs/hp_A_LEVEL.bin.lock, logs/hp_B_LEVEL.bin.lock) compared step by step, a line per level (p1 = new memory as it is, p2 = filled with 0xcd: who reads what was never written?)"""
import glob, os, sys; sys.dont_write_bytecode = True; H = "."; sys.path.insert(0, H + "/fps"); import locksteps
a, b = sys.argv[1:3]; bad = 0
for f in sorted(glob.glob(f"{H}/logs/hp_{a}_*.bin.lock")):
    l = os.path.basename(f)[4 + len(a):-9]
    if not os.path.exists(f"{H}/logs/hp_{b}_{l}.bin.lock"): continue
    L = []
    try: locksteps.compare(f"hp_{a}_{l}", f"hp_{b}_{l}", 8, L.append)
    except BaseException as e: print(f"{l:28} {e!r}"); bad += 1; continue
    c = locksteps.compare; real = {k: v for k, v in c.first.items() if k not in c.clones}; last = L[-1]
    if "ALL THE SAME" in last or (not real and "random" not in " ".join(L) and "somewhere else" not in " ".join(L)): print(f"{l:28} same ({last.split()[1]} steps)" + ("" if "ALL THE SAME" in last else "  copies differ"))
    else: bad += 1; print(f"{l:28} DIFFERS\n    " + "\n    ".join(x[:300] for x in L[1:]))
print(bad, "levels differ")
