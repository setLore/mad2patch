#!/usr/bin/env python3
"""waits.py: which synchronisation imports every DLL of the game has, and every place that uses one (function, offset). waits.py [DLL ...]"""
import sys, re, os, glob, bisect, struct
sys.path.insert(0, "./tools")
import gamedis
W = r"WaitFor|Critical|Semaphore|Event[AW]?$|Mutex|Sleep|SwitchToThread|Thread|Interlocked|timeSetEvent|timeBeginPeriod|SignalObject|MsgWait|QueueUserAPC|Fiber|WaitableTimer|TryEnter|PeekMessage|GetMessage|WaitMessage|SendMessage|GetOverlapped|ReadFile|ReadFileEx|AsyncKey"
names = sys.argv[1:] or sorted({os.path.basename(f)[:-4] for f in glob.glob("./test/**/*.dll", recursive=True) if "mad2patch" not in f})
for n in names:
    try: D = gamedis.Dll(n)
    except StopIteration: print("??", n); continue
    except Exception as e: print("??", n, repr(e)); continue
    want = {r: i for r, i in D.imp.items() if re.search(W, i.split("!")[1]) and not re.search("DeleteCritical|InitializeCritical", i)}
    print("==", n, "imports:", " ".join(sorted(i.split("!")[1] for i in want.values())))
    vs, va, rs, ro = D.sec[0]; T = D.d[ro:ro + vs]; st = sorted(D.names)
    for i in range(len(T) - 5):
        t = struct.unpack_from("<I", T, i)[0] - D.base
        if t in want:
            k = bisect.bisect(st, va + i) - 1
            print("  ", hex(va + i), want[t].split("!")[1], "in", hex(st[k]), D.names[st[k]][:100])
