"""mid.py NAME...: how much was blended (NAME.bin.mid of my test build), sums at the end of the run"""
import sys, numpy as np
for n in sys.argv[1:]:
    try: v = np.fromfile(f"./logs/{n}.bin.mid", "<i4"); v = v[:len(v) // 8 * 8].reshape(-1, 8)[-1]; print(f"{n:44} step {v[0]:5}: figures blended {v[1]:7}, not (new or another pose) {v[2]:5}, bones {v[3]:8}, first axis only {v[4]:6}, pictures after a cut {v[5]:4}, other thread {v[6]}, changed within a step {v[7]}")
    except Exception as e: print(n, e)
